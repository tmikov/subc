# Clang 18 expression and initializer diagnostics: catalog for subc stage 1, part 6

Measured with Ubuntu clang 18.1.3: `clang -std=c11 -fsyntax-only --target=x86_64-linux-gnu`
(targets and flags noted per case), every input at file scope as stage 1 sees it. The `.td`
names come from llvmorg-18.1.3 `DiagnosticSemaKinds.td` (/tmp/p4research/llvm) and the Parse,
Common, Lex and Groups `.td` files (/tmp/p5research/decl-work/td). Clang sources quoted
(`SemaLookup.cpp`, `SemaDecl.cpp`, `SemaInit.cpp`, `SemaChecking.cpp`, `Expr.cpp`,
`TypoCorrection.h`, tag llvmorg-18.1.3) are in /tmp/p6research/llvm.
Raw cases: /tmp/p6research/cases/*.txt; regenerate a section with
`python3 /tmp/p6research/tools/run.py /tmp/p6research/cases/X.txt out.md` (it runs the
default, `-pedantic`, `-pedantic-errors`, the `@also` flag sets, the other three targets where a
case says `@targets`, and `-Xclang -ast-dump`).

Facts already measured elsewhere and not repeated here: integer constant evaluation, overflow,
shifts, division, promotions and the usual arithmetic conversions (part 4,
`doc/superpowers/research/2026-12-19-consteval-integer.md`, §0 and §10); floating constants
(`2026-12-19-consteval-float.md`); GNU folding of `(unsigned long)&((T *)0)->m` in each ICE
context, `_Static_assert`, `extern int x = 1;`, redefinitions with initializers and syntax errors
inside initializers (part 5, `2026-12-19-declarations-clang-diagnostics.md` 3.05, 3.18,
4.26-4.28, 7.21).

## Legend

Same as part 5. Each case: the input (`t.c`), Clang's default output (`t.c:LINE:COL:` is the
caret position; source and caret lines dropped), `fix-it:` lines, then `-pedantic adds:` (only
the extra lines) or `-pedantic: same.`, `-pedantic-errors makes errors of:`, extra runs, then
`AST:` (depth 2, addresses and ranges removed; `@deep` cases print the whole tree). For
`--target=` runs only the lines that differ from x86_64-linux-gnu are shown (`-` missing, `+`
added). `<name:Kind>` is the `.td` def, matched by text and, when the line has `[-Wflag]`, by
the def's group:

- `Error`: always an error.
- `Warning`: on by default; `+DefaultIgnore` = off by default. `-pedantic-errors` leaves it.
- `ExtWarn`: on by default; `-pedantic-errors` makes it an error; `__extension__` does not
  silence it. `ExtWarn+DefaultError`: an error by default, lowered by `-Wno-error=<flag>`,
  removed by `-Wno-<flag>`; `-w` does **not** silence it (measured for `-Wint-conversion`,
  `-Wincompatible-function-pointer-types`, `-Wimplicit-function-declaration`).
- `Extension`: off by default; `-pedantic` warns, `-pedantic-errors` errs, `__extension__`
  silences. With no group Clang prints `[-Wpedantic]`.
- In a system header (`-isystem`) every Warning, ExtWarn and Extension is dropped, **including
  the DefaultError ExtWarns** (`int *p = 1;`, an excess initializer, an implicit function
  declaration in a header: no output, with or without `-pedantic-errors`). Errors remain.

## Summary: the rules Clang applies (C11 mode)

### Value categories and conversions of operands

- An identifier of an object, `*p`, `a[i]`, `s.m` (if `s` is an lvalue), `p->m`, a string
  literal and a compound literal are lvalues (AST `lvalue`). `g().m` and `g().arr` are not
  (C11: `&g().m` is "cannot take the address of an rvalue"; `g().arr + 0` still decays to
  `int *`). `(x)` keeps the category; `(i, i)`, `i ? i : j`, casts, `++i` are rvalues ("expression
  is not assignable", "assignment to cast is illegal, lvalue casts are not supported").
  `_Generic` and `__builtin_choose_expr` take the category of the chosen operand (7.01, 8.05).
- Lvalue conversion is the node `ImplicitCastExpr <LValueToRValue>`; its type drops qualifiers
  (`__typeof__(cx + 0)` is `int`; `(const int)i` has type `int`). Array-to-pointer
  (`<ArrayToPointerDecay>`) and function-to-pointer (`<FunctionToPointerDecay>`) happen
  everywhere but under `sizeof`, `__typeof__`, `_Alignof`, unary `&` and a string literal
  initializing a character array. `__typeof__` keeps qualifiers and array types
  (`__typeof__(cs.arr)` = `const int[3]`). `_Generic` lvalue-converts its controlling expression
  (`ci` selects `int`, `a` selects `int *`, `f` selects `void (*)(void)`) and warns on
  associations that can never match (7.03).
- Other implicit cast kinds in initializers and arguments (16.01, 6.05, 4.06): `NullToPointer`
  (`0` and `(void *)0` to any pointer; on top of a `CStyleCastExpr <NullToPointer>`), `NoOp`
  (adding qualifiers to a pointee), `BitCast` (pointer to pointer), `PointerToBoolean`,
  `IntegralToBoolean`, `IntegralCast`, `IntegralToFloating`, `FloatingCast`,
  `FloatingToIntegral`, `PointerToIntegral`, `IntegralToPointer`, `ToVoid`. Default argument
  promotions (variadic and unprototyped calls): `float` to `double` (`FloatingCast`), small
  integers to `int` (`IntegralCast`), structures passed as `LValueToRValue`.
- Result types: comparisons, `!`, `&&`, `||` are `int`; `p - q` is `long` on all four targets;
  `p + n` is `p`'s type; `++`/`--` and compound assignments have the left operand's type
  (unqualified); the comma has the right operand's type after lvalue conversion (`(1, a)` is
  `int *`); `'a'` is `int`; `-e` of an enumeration with no negative constant is `unsigned int`.
  `?:` (2.04, 2.05): both arithmetic, the usual conversions; same struct, that struct; pointer
  and null pointer constant, the pointer; pointer and `void *`, `void *` with the union of the
  qualifiers (`i ? cp : v` = `const void *`); both pointers to compatible types with different
  qualifiers, the union (`const volatile int *`); both `void`, `void`; **mismatched pointers:
  `void *` with the ExtWarn `pointer type mismatch`**; **pointer and integer: the pointer type
  with the ExtWarn `pointer/integer type mismatch in conditional expression`**; one side void:
  `void` with the Extension `C99 forbids conditional expressions with only one void side`;
  struct and anything else: error `incompatible operand types`.
- String literal types: `"ab"` and `u8"ab"` `char[3]`, `L"ab"` `int[3]` (x86-64 Linux and both
  macOS) / `unsigned int[3]` (AArch64 Linux: `wchar_t` is `unsigned int`), `u"ab"`
  `unsigned short[3]`, `U"ab"` `unsigned int[3]`. Not `const` (with `-Wwrite-strings` they are).

### Constraint violations: errors versus warnings in Clang 18

Assignment, initialization, argument passing (and return, in stage 2) share one check and one
set of texts: `assigning to 'T' from 'U'`, `initializing 'T' with an expression of type 'U'`,
`passing 'U' to parameter of type 'T'` + `note: passing argument to parameter 'x' here` at the
parameter. Carets: an assignment's at the `=` operator, an argument's at the argument, an
initializer's **at the declarator name** (`int *p2 = 1;` col 6, `struct S s = 1;` col 10); the
value-changing conversion warnings (`-Wliteral-conversion` and kin) are at the value instead
(`char c = 300;` col 10), and an element of a braced list at the element.

| Source / target | Clang 18 | .td, flag |
|---|---|---|
| arithmetic <-> struct/union, floating <-> pointer, struct <-> other struct | **error** `... incompatible type ...` | err_typecheck_convert_incompatible |
| integer <-> pointer (not a null pointer constant) | **error by default** `incompatible integer to pointer conversion ...` / `incompatible pointer to integer conversion ...` (+ `; dereference with *`, `; take the address with &`, `; remove &` with a fix-it when that would fix it) | ext_typecheck_convert_int_pointer / _pointer_int, ExtWarn+DefaultError, -Wint-conversion |
| function pointer <-> incompatible function pointer | **error by default** `incompatible function pointer types ...` | ext_typecheck_convert_incompatible_function_pointer, ExtWarn+DefaultError, -Wincompatible-function-pointer-types |
| object pointer <-> incompatible object pointer (also `void (*)(void)` <- `int *`, `int (*)[3]` <- `int (*)[4]`, `void **` <- `int **`) | **warning** `incompatible pointer types ...` | ext_typecheck_convert_incompatible_pointer, ExtWarn, -Wincompatible-pointer-types |
| pointer losing qualifiers | warning `... discards qualifiers`; nested: `... discards qualifiers in nested pointer types` | ext_typecheck_convert_discards_qualifiers / ext_nested_pointer_qualifier_mismatch, ExtWarn, -Wincompatible-pointer-types-discards-qualifiers |
| `int *` <-> `unsigned *`, `char *` <-> `signed/unsigned char *` | warning `... converts between pointers to integer types with different sign` / `... where one is of the unique plain 'char' type and the other is not` | ext_typecheck_convert_incompatible_pointer_sign, ExtWarn, -Wpointer-sign |
| `void *` <-> function pointer | silent; -pedantic `... converts between void pointer and function pointer` | ext_typecheck_convert_pointer_void_func, Extension, -Wpedantic |
| null pointer constant that is not a literal `0`/`0L`/`0u`/`(0)`/`(void *)0` (`'\0'`, `(1 - 1)`, `(char)0`, `(long)0`, `0 * 5`, `1 == 2`, `1 > 2 ? 0 : 0`) | warning `expression which evaluates to zero treated as a null pointer constant of type 'int *'` | warn_non_literal_null_pointer, Warning, -Wnon-literal-null-conversion |
| `(0, 0)` to a pointer | error -Wint-conversion (not a null pointer constant) | |

Operators (sections 1-6): every invalid operand combination is an **error** with
`invalid operands to binary expression ('T' and 'U')` (caret at the operator) or `invalid
argument type 'T' to unary expression`, except these, which are diagnostics only:

| Construct | Text | Kind, flag |
|---|---|---|
| `p == l`, `p < l`, `p == v` (object `T *` vs `void *` too), `fp == gp` | comparison of distinct pointer types ('T' and 'U') | ExtWarn, -Wcompare-distinct-pointer-types |
| `p == 1`, `p == i` | comparison between pointer and integer ('int *' and 'int') | ExtWarn, -Wpointer-integer-compare |
| `p < i` | ordered comparison between pointer and integer ('int *' and 'int') | ExtWarn, no group (prints no flag) |
| `p < 0`, `0 > p` | ordered comparison between pointer and zero ('int *' and 'int') is an extension | Extension, -Wpedantic |
| `fp < gp`, `fp < fp` | ordered comparison of function pointers ('T' and 'U') (and the distinct-types warning if they differ) | ExtWarn, -Wordered-compare-function-pointers |
| `fp == v` | equality comparison between function pointer and void pointer ('T' and 'void *') | Extension, -Wpedantic |
| `p == '\0'` | comparing a pointer to a null character constant; did you mean to compare to (void *)0? + fix-it `NULL` | Warning, -Wpointer-compare |
| `v + 1`, `v - v`, `v++`, `v += 1`, `v[0]` | arithmetic on a pointer to void is a GNU extension / arithmetic on pointers to void is a GNU extension (`v - v`) / subscript of a pointer to void is a GNU extension | Extension, -Wgnu-pointer-arith |
| `fp + 1`, `f + 1`, `fp - fp`, `fp++` | arithmetic on a pointer to the function type 'void (void)' is a GNU extension / ... on pointers to the function type ... | Extension, -Wgnu-pointer-arith |
| `sizeof(void-expr)`, `sizeof f` | invalid application of 'sizeof' to a void type / to a function type | Extension, -Wpointer-arith |
| `*v`, `*cv`, `*vv` (any qualifiers) | ISO C does not allow indirection on operand of type 'void *' (type `void`); not in an unevaluated operand (`sizeof(*v)`, `typeof(*v)`, the controlling expression of `_Generic`) and not as the direct operand of `&` (`&*v`; `&(*v)` warns); given in the constant expressions of declarations, in an unselected `_Generic` association and after `0 &&`; `__extension__` does not silence it. `sizeof(*v)` then gives the sizeof-void Extension | ExtWarn, -Wvoid-ptr-dereference |
| `(*vv, 2)` (`volatile void`) | expression result unused; assign into a variable to force a volatile load (instead of the comma's `left operand ... has no effect`; at the right operand of a `?:`, as that warning) | Warning, -Wunused-volatile-lvalue |
| `~cd`, `cd++` | ISO C does not support '~' for complex conjugation of '_Complex double' / ISO C does not support '++'/'--' on complex integer type '_Complex double' | Extension, -Wpedantic |
| `i ?: 2` | use of GNU ?: conditional expression extension, omitting middle operand | Extension, -Wgnu-conditional-omitted-operand |
| `(struct S)s` | C99 forbids casting nonscalar type 'struct S' to the same type | Extension, -Wpedantic |
| `(union U)i` | cast to union type is a GNU extension (member type absent: error `cast to union type from type 'double' not present in union`) | Extension, -Wgnu-union-cast |
| `(int)p`, `(char)p`, `(short)p`, `(int)fp` | cast to smaller integer type 'int' from 'int *' (caret at `(`) | Warning, -Wpointer-to-int-cast (`(enum E)p`: -Wpointer-to-enum-cast) |
| `(int *)c`, `(int *)i`, `(fp-type)i` | cast to 'int *' from smaller integer type 'int' | Warning, -Wint-to-pointer-cast (not for `_Bool`, an enumeration, `__int128`) |
| `_Generic(i, const int: ...)` | due to lvalue conversion of the controlling expression, association of type 'const int' will never be selected because it is qualified (`... of array type` for `int[3]`) | Warning, -Wunreachable-code-generic-assoc |
| `_Generic(int, ...)` | passing a type argument as the first operand to '_Generic' is a Clang extension | Extension, -Wgeneric-type-extension |
| `sizeof(i = 1)`, `sizeof(i++)` | expression with side effects has no effect in an unevaluated context (caret at the start of the operand, the `(` of `sizeof(...)`) | Warning, -Wunevaluated-expression |
| `(1, 2)` | left operand of comma operator has no effect (caret at the left operand) | Warning, -Wunused-value |
| `sizeof((i, a))` | sizeof on pointer operation will return size of 'int *' instead of 'int[3]' | Warning, -Wsizeof-array-decay |
| `"abc" + 1` | adding 'int' to a string does not append to the string + note `use array indexing to silence this warning` + 3 fix-its | Warning, -Wstring-plus-int |
| `fk(1)` with `int fk();` | passing arguments to 'fk' without a prototype is deprecated in all versions of C and is not supported in C23 | Warning, -Wdeprecated-non-prototype |
| wrong argument count to a K&R definition | too few arguments in call to 'fk2' / too many arguments in call to 'fk2' (no note) | Warning, no group |
| `undeclared(1)` (even at file scope, even in `sizeof`) | call to undeclared function 'undeclared'; ISO C99 and later do not support implicit function declarations | ExtWarn+DefaultError, -Wimplicit-function-declaration |
| `abs(1)`, `strlen("x")` undeclared | call to undeclared library function 'abs' with type 'int (int)'; ... + note `include the header <stdlib.h> or explicitly provide a declaration for 'abs'` | ExtWarn+DefaultError, -Wimplicit-function-declaration |
| `__builtin_nonexistent(1)` | use of unknown builtin '__builtin_nonexistent' | Warning+DefaultError, -Wimplicit-function-declaration |
| `__func__` at file scope | predefined identifier is only valid inside function | Warning, -Wpredefined-identifier-outside-function |

### Unevaluated operands (`sizeof`, `__typeof__`, `_Alignof`, unselected `_Generic` associations, prototype bounds)

Every type constraint is checked in full (calls against prototypes, assignment constraints,
`&` of a bit-field, unselected `_Generic` associations, the unchosen `__builtin_choose_expr`
operand). Which value-based diagnostics are emitted depends on the diagnostic and on the
context, not on one rule (measured with Clang 18 on the four targets):

- Clang's "run-time behaviour" warnings (its `DiagRuntimeBehavior()`: `division by zero is
  undefined`, `remainder by zero ...`, `shift count >= width of type`, `shift count is negative`,
  `shifting a negative signed value is undefined`, `-Warray-bounds`) are given where they are
  made, in a potentially evaluated expression: an initializer, including the operands of `&&`,
  `||` and `?:` the condition leaves out, the unselected associations of `_Generic` and the
  operand `__builtin_choose_expr` does not choose (`int y = _Generic(1, int: 1, default:
  1 / 0);` warns). Never in `sizeof`, `__typeof__` or `_Alignof`, nor in the constant expressions
  of declarations (array bounds, enumerators, bit-field widths, `_Static_assert`, prototype
  bounds). `-Warray-bounds` follows Clang's CheckArrayAccess(): the operands of operators and
  calls, and the whole initializer; a subscript that is the selected association of `_Generic`
  is not looked at.
- The conversion warnings (`-Wconstant-conversion`, `-Wliteral-conversion`, `-Wenum-conversion`,
  `-Wpointer-bool-conversion`, `-Wbitfield-constant-conversion`, ...) are given once the
  expression is complete, by a walk that follows the selected association of `_Generic` and the
  chosen operand of `__builtin_choose_expr` alone (`(c = 300)` in an unselected one: no warning)
  and does not enter `sizeof` and `_Alignof`. It also runs on the condition of `_Static_assert`,
  where the warnings that are run-time behaviour (`-Wconstant-conversion`,
  `-Wimplicit-const-int-float-conversion`) are not given but the others are (a floating literal
  to `_Bool`, a bit-field, `converting the result of '?:' with integer constants to a boolean`).
- Side effects (an assignment, `++`, `--`, `__builtin_va_arg`, an atomic builtin; not a call,
  not from a macro) in `sizeof`, `_Alignof` and the controlling expression of `_Generic` give
  `-Wunevaluated-expression`, at the operand; not in `__typeof__`; in a prototype bound only in
  a `sizeof` there (`int a[n = 3]`: silent, 15.01; `int (*q)[sizeof(n = 1)]`: the warning).

Whether a diagnostic is emitted is a separate question from whether constant evaluation visits
the branch: the evaluation of an initializer folds only what the condition selects, whatever
warnings the other operands drew when they were made.

### Static initializers (goal 5)

`Sema::CheckForConstantInitializer` (SemaDecl.cpp) calls `Expr::isConstantInitializer`
(Expr.cpp:3262) and reports `error: initializer element is not a compile-time constant`
(err_init_element_not_constant, no note) at **`Culprit->getExprLoc()`**. The walk descends into
initializer lists (each element; a bit-field member must evaluate as an integer, else the
element is the culprit), parentheses, the selected `_Generic` association, the chosen
`__builtin_choose_expr` operand, `__extension__`, a compound literal's initializer, and casts of
kind `NoOp`, `LValueToRValue`, `ToUnion`, `NullToPointer`. Any other node is accepted if it
evaluates (as a value or an address constant) **allowing signed overflow and floating division
by zero**, otherwise it is the culprit. `getExprLoc` is the operator for a binary operator
(`1 + g * 2`: col of `+`; `(long)&g * 2`: the `*`; `(1, g)`: the `,`), the operator for a
unary one (`*&g`, `&tg`, `&arr[g]`: col of `*`/`&`), the member name for `.`/`->` (`s.a`: col of
`a`), the begin for a cast, a conditional, a call or a subscript (`arr[1]`: col of `arr`), the
name for an identifier (`{1, g}`: col of `g`).

Accepted beyond C11 6.6 (measured, 12.01-12.03, 7.05, 11.05, 13.02): `const` objects with
constant initializers (`const int k = 5; int x = k;`, `struct S s5 = cs;`); compound literals
of scalar or record type (`int x = (int){5};`, `struct S s = (struct S){1, 2};`,
`((struct S){1, 2}).b`; but `((int[]){1, 2})[1]` is rejected); `"abc"[1]`, `*"abc"`; `&g - &g`
and `&arr[3] - &arr[1]`; `(char *)&arr[4] - (char *)arr`; `&g == &g`, `&g == 0` (with
-Wtautological-pointer-compare), `!&g`, `&g ? 1 : 2` (with -Wpointer-bool-conversion); `0 && g`,
`1 || g`, `0 ? g : 1`; `(long)&g`, `(unsigned long long)&g`, `(__int128)&g`, `(long)f`,
`(long)&g + 1`, `(int *)(long)&g`, `(_Bool)&g`; `&((struct S *)0)->b[1]` and its cast to
`unsigned long`; `__builtin_huge_val()`, `__builtin_inf*()`, `__builtin_nan("")`,
`__builtin_strlen("abc")`; `1 << 40` (part 4). Rejected: `(int)&g`, `(char)&g`,
`(short)(long)&g`, `(long)(int)(long)&g` (the narrowing cast is the culprit, after the
-Wpointer-to-int-cast warning), `(long)&g * 2`, `(long)&g == 0`, `(double)(long)&g`,
`(long)&arr[4] - (long)&arr[0]`, `&tg` of a `_Thread_local`, `1 / 0` (with -Wdivision-by-zero),
any read of a non-const object, any call but the builtins above.

`int i2 = &g;` gives two errors: -Wint-conversion at the declarator and the constant error at
`&g` (the integer is narrower than a pointer); `long l2 = &g;` gives only the -Wint-conversion
error.

### Initializers (sections 9-12)

- Brace elision is silent by default; `-Wmissing-braces` (off, in `-Wall`) gives `suggest
  braces around initialization of subobject` with two fix-its per subobject (10.03). `{0}` and
  `{{0}}` never warn. `-Wmissing-field-initializers` (off) gives `missing field 'b'
  initializer` at the closing brace (11.05).
- `{}` is the Extension `use of an empty initializer is a C23 extension` (-Wc23-extensions);
  `int a[] = {}` is `int[0]` and adds `zero size arrays are an extension`.
- Excess elements: ExtWarn -Wexcess-initializers, `excess elements in scalar|array|struct|union
  initializer` (caret at the first excess element), `excess elements in char array
  initializer`, `initializer-string for char array is too long` (caret at the string). An
  exact fit without the NUL (`char s[3] = "abc"`) is silent, also with `-Wc++-compat`.
- `int y3 = {{1}};` ExtWarn `too many braces around scalar initializer`
  (-Wmany-braces-around-scalar-init), once per extra brace; `union U u8 = {{1}}`, `char s6[] =
  {{"abc"}}`: Warning `braces around scalar initializer` (-Wbraced-scalar-init) with removal
  fix-its.
- Overrides: Warning `initializer overrides prior initialization of this subobject` (or
  `initializer partially overrides ...`) + note `previous initialization is here`,
  -Winitializer-overrides, **on by default in C**, also for unions (`.i = 1, .f = 2`) and for a
  range followed by an element (`[0 ... 3] = 1, [2] = 5`).
- Designators: `field designator 'z' does not refer to any field in type 'struct P'` (with
  typo correction `; did you mean 'abcd'?` + note under the member rule below), `array
  designator cannot initialize non-array type 'struct P'`, `field designator cannot initialize
  a non-struct, non-union type 'int[2]'`, `array designator index (3) exceeds array bounds
  (3)`, `array designator value '-1' is negative`, `array designator range [3, 1] is empty`,
  `expression is not an integer constant expression` / `integer constant expression must have
  integer type, not 'double'`; `{.m = 1}` on a scalar: `initialization of non-aggregate type
  'int' with a designated initializer list`. GNU `[a ... b]`: Extension `use of GNU array range
  extension` (-Wgnu-designator); `{ y: 1 }`: **ExtWarn** `use of GNU old-style field designator
  extension` (-Wgnu-designator, on by default). C89: `designated initializers are a C99
  feature` (-Wc99-designator).
- Flexible array members: `{1, {2, 3}}`, `{1}`, `{.d = {1}}`, `{1, 2, 3}` (brace elision into
  the FAM): Extension `flexible array initialization is a GNU extension`
  (-Wgnu-flexible-array-initializer, part 5's table); errors for `struct F f5[2] = {{1, {2}}}`
  and a nested FAM struct (`initialization of flexible array member is not allowed` + note
  `initialized flexible array member 'd' is here`), `.d[2] = 5` (`designator into flexible
  array member subobject` and `flexible array requires brace-enclosed initializer`, each with
  the note).
- Character arrays: `char[]` from `"abc"` is `char[4]`, `{"abc"}` too; `signed`/`unsigned
  char` arrays accept narrow strings; wide strings need a `wchar_t`-compatible element:
  `initializing char array with wide string literal`, `initializing wide char array with
  non-wide string literal`, `initializing wide char array with incompatible wide string
  literal`; any other array from a non-list: `array initializer must be an initializer list`,
  `... or string literal` (character element), `... or wide string literal` (element type
  compatible with `wchar_t`, `char16_t` or `char32_t`, which is target dependent: 10.05).
  `int arr[] = (int[]){1, 2}` / `char s[] = (char[]){"a"}`: Extension `initialization of an
  array of type 'int[]' from a compound literal of type 'int[2]' is a GNU extension`
  (-Wgnu-compound-literal-initializer).
- `typedef int T = 1;`, `int fn(void) = 1;`: `illegal initializer (only variables can be
  initialized)`; incomplete types: `variable has incomplete type 'struct I'` + note.
  `_Complex double cd = {1, 2}`: Extension `complex initialization specifying real and
  imaginary components is an extension` (-Wcomplex-component-init).

### Default-on implicit-conversion warnings (initializers, assignments, arguments; never in unevaluated operands, see above for the selected operands)

| Text | Flag (kind) | Example |
|---|---|---|
| implicit conversion from 'double' to 'int' changes value from 1.5 to 1 | -Wliteral-conversion (Warning) | `int a = 1.5;`, `_Bool b = 0.5;` (`to true`), `int a2 = -1.5;` |
| implicit conversion of out of range value from 'double' to 'int' is undefined | -Wliteral-conversion | `int b = 1e10;`, `unsigned u = -1.5;` |
| implicit conversion from 'int' to 'char' changes value from 300 to 44 | -Wconstant-conversion | `char c = 300;`, `short s = 70000;`, `int z = 2147483648;` (from 'long'); `char c = 255;` only where `char` is signed (not AArch64 Linux) |
| implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216 | -Wimplicit-const-int-float-conversion | also `double d = 9007199254740993LL;` |
| implicit truncation from 'int' to bit-field changes value from 4 to -4 | -Wbitfield-constant-conversion | `struct B { int a : 3; } b = {4};` |
| implicit truncation from 'int' to a one-bit wide bit-field changes value from 1 to -1 | -Wsingle-bit-bitfield-constant-conversion | `int c : 1` initialized with 1 |
| implicit conversion from enumeration type 'enum E' to different enumeration type 'enum F' | -Wenum-conversion (on in C) | `enum F e1 = A;` |
| address of 'g' will always evaluate to 'true' / address of function 'fn' will always evaluate to 'true' (+ note `prefix with the address-of operator to silence this warning`) | -Wpointer-bool-conversion | `_Bool b = &g;`, `_Bool b2 = fn;` |
| magnitude of floating-point constant too large for type 'long double'; maximum is 1.7976931348623157E+308 | -Wliteral-range (Lex) | `double d = 1e400L;` on arm64-apple-macos only |

Silent by default (no warning at all): `unsigned char uc = -1;`, `unsigned u = -1;`,
`unsigned short us = -1;`, `_Bool bo = 2;`, `_Bool bq = 1.0;`, `int a3 = 2.0;`, `float f3 =
0.1;`, `float f2 = 1e40;` (becomes infinity), `char cc3 = -1` on AArch64.

Off by default (the `-Wconversion` family, 9.02): -Wsign-conversion (`implicit conversion
changes signedness: 'int' to 'unsigned int'`), -Wimplicit-float-conversion (`implicit
conversion loses floating-point precision: 'double' to 'float'`, also for `float f = 1e40`),
-Wfloat-conversion (`implicit conversion turns floating-point number into integer: 'double' to
'int'`), -Wshorten-64-to-32 (`implicit conversion loses integer precision: 'long' to 'int'`),
-Wimplicit-int-conversion (`... 'int' to 'char'`), -Wimplicit-int-float-conversion (`implicit
conversion from 'int' to 'float' may lose precision`), -Wstring-conversion,
-Wbitfield-enum-conversion. `-Wconversion` = bool-, constant-, enum-, bitfield-enum-, float-,
shorten-64-to-32, int-, implicit-int-, implicit-float-, literal-, non-literal-null-, null-,
objc-literal-, sign-, string-conversion (DiagnosticGroups.td:939). `-Wall -Wextra` turns on
none of them. Other off-by-default warnings measured: -Wmissing-braces (in `-Wall`),
-Wmissing-field-initializers (`-Wextra`), -Wchar-subscripts, -Warray-bounds-pointer-arithmetic,
-Wcast-qual, -Wcast-align, -Wcast-function-type(-strict), -Wwrite-strings.

### GNU folding beyond ICEs (13.01, 13.02; part 5's 4.26-4.28 for the basics)

In an ICE context an expression that is not an ICE but that Clang's evaluator folds is
accepted: an array bound at file scope gets the ExtWarn `variable length array folded to
constant array as an extension` (-Wgnu-folding-constant, caret at the declarator name); an
enumerator, a bit-field width or `_Static_assert` gets the Extension `expression is not an
integer constant expression; folding it to a constant is a GNU extension` (caret at the start
of the expression), followed by `note: this conversion is not allowed in a constant expression`
only when the offending node is a pointer-to-integer cast (the `offsetof` idioms), and by no
note for a read of a `const int` (`int b1[ci]`, `enum { F1 = ci }`), a string subscript
(`"abc"[1]`), a compound literal (`(int){3}`), `&g != 0` (plus -Wtautological-pointer-compare),
`0 && g`, `1 || g`. Folded: `(unsigned long)&((struct S *)0)->m[2]`, its difference with
another member's, `(char *)&((S *)0)->m[2] - (char *)0`, `(int)(long)&...`, `1 + ...`.
Genuine ICEs (silent): `__builtin_offsetof`, `__builtin_strlen("abc")`,
`__builtin_constant_p(g) ? 1 : 2`, `__builtin_types_compatible_p`, `__builtin_expect(4, 0)`,
`sizeof(f())`, `sizeof(r().c)`, `(int)1.5 + (int)2.5` (a floating literal cast directly is
allowed), `_Generic`. Not foldable: `(long)&g` (array bound: `variable length array declaration
not allowed at file scope`; enumerator: `expression is not an integer constant expression` +
the conversion note), a call. A call in `sizeof` is checked against the prototype (`sizeof(fa(1,
2))`: `too many arguments`) though not evaluated. In a static initializer the same folds are
silent (no pedantic warning), e.g. `unsigned long a5 = (unsigned long)&((struct S *)0)->m[2];`
and even `char a7 = (char)(unsigned long)&((struct S *)0)->m[2];`.

### Typo correction (whether subc emulates it is a design call; measured behaviour)

Text: `use of undeclared identifier 'fooo'; did you mean 'foo'?` (err_undeclared_var_use_suggest)
with a replacement fix-it and `note: 'foo' declared here` (note_previous_decl) at the
declaration's name; `no member named 'baz' in 'struct S'; did you mean 'bar'?`
(err_no_member_suggest); `field designator 'abcdX' does not refer to any field in type 'struct
S'; did you mean 'abcd'?`. Without a candidate: `use of undeclared identifier 'xyz'`, `no
member named 'b' in 'struct S'`. Every occurrence is corrected again (no caching of the
diagnostic, 3.03). Observed rules (3.01, 3.02, and probes):

- Identifiers in expressions (delayed typo correction): the typo must be at least 3 characters;
  a candidate must satisfy `|len(typo) - len(name)| * 3 <= len(typo)` and edit distance
  (insert, delete, replace, case-sensitive) `<= (len(typo) + 2) / 3`; the smallest distance
  wins; a tie gives no suggestion (`abc` with `abd` and `abe` declared). Candidates include the
  keywords that can start an expression (`cnt` -> `int`, `intt` -> `int`, `sizeoff` ->
  `sizeof`; `retrun` gets nothing). Correcting to `int` or `sizeof` adds a second error,
  `reference to overloaded function could not be resolved; did you mean to call it?`, at the
  `sizeof` operand.
- Members (`.`, `->`) and field designators are stricter: also `len(typo) / distance >= 3`
  (`s.abcdX` -> `abcd`, but `s.aXYd` and `s.abcXYZgh` get nothing, while the identifier
  `abcXYZgh` is corrected).
- `__builtin_offsetof(struct S, nope)`: no correction, and the record is spelled without its
  tag keyword: `no member named 'nope' in 'S'` (caret at `__builtin_offsetof`).

### Other facts worth carrying

- `__builtin_offsetof` (8.01, 8.02): result `unsigned long` (size_t); an integer constant
  expression (no folding warning anywhere); member designators `.m`, `[i]`, nested, anonymous
  members, past-the-end and negative indexes and FAM indexes all accepted silently
  (`b[10]`, `b[-1]`, `fam[3]`); a non-constant index makes it non-constant (`initializer
  element is not a compile-time constant` / VLA at file scope). Errors: `cannot compute offset
  of bit-field 'bf'` + note `bit-field is declared here`; `offsetof requires struct, union, or
  class type, 'int' invalid` (also for `a.x` on an `int` member); `offsetof requires array type,
  'int' invalid`; `offsetof of incomplete type 'struct I'` + note; `array subscript is not an
  integer`; `expected identifier`. A type defined inside is the Extension `defining a type
  within '__builtin_offsetof' is a Clang extension` (-Wgnu-offsetof-extensions).
- Statement expressions at file scope: `statement expression not allowed at file scope`
  (err_stmtexpr_file_scope) at `(`, in initializers, `sizeof`, array bounds and `__typeof__`;
  -pedantic adds `use of GNU statement expression extension` at `{`.
- `__builtin_types_compatible_p(T, U)`: `int`, an ICE; ignores top-level qualifiers;
  `int[]`/`int[3]` 1; `char`/`signed char` 0; `long`/`long long` 0; enum with its compatible
  type 1; `int (*)()` / `int (*)(int)` 1; `void`/`void` 1; an expression operand is `expected a
  type`.
- `__builtin_choose_expr(c, a, b)`: type and category of the chosen operand; both operands
  are type-checked; a non-constant or non-integer condition is `'__builtin_choose_expr'
  requires a constant expression` (at the condition).
- `__builtin_constant_p(x)` is an ICE (1 for `1` and `"abc"`, 0 for `i`); `__builtin_expect(e,
  c)` is an ICE when `e` is (parameter type `long`: passing a pointer is the -Wint-conversion
  error). `__builtin_classify_type`: 0 `void`, 1 integer (also `char`, enumerations, `__int128`),
  4 `_Bool`, 5 pointer (also arrays, functions and string literals after decay), 8 real
  floating, 9 complex, 12 structure, 13 union.
- `-Warray-bounds` (Warning, on) fires in evaluated file-scope initializers only: `&a[5]`, `&a[-1]`,
  `a[5]`, `&t.f[3]`, `&"abc"[5]`, `&a[1000000000000]`: `array index 5 is past the end of the array
  (that has type 'int[4]')` / `array index -1 is before the beginning of the array` + note
  `array 'a' declared here` at the declaration (no note for a string literal). `&a[4]`,
  `&m[1][3]`, `&m[2][0]` are silent.
- Prototype bounds (15.01): a parameter is in scope for the later parameters' bounds
  (`int a[n]` is adjusted to `int *`, the bound evaluated nowhere; `int (*p)[n]` keeps the VLA
  type `int (*)[n]`; `sizeof(n)` is the constant 4); a parameter used before it is declared is
  `use of undeclared identifier 'n'` and the parameter becomes `int` and invalid; a
  non-integer bound is `size of array has non-integer type 'double'`.
- Expression `__typeof__` (15.02) keeps qualifiers and array/function types (`__typeof__(fn)
  t4;` declares a function); `__typeof__((void)0) t8;` is `variable has incomplete type
  'typeof ((void)0)' (aka 'void')`.

## Catalog

### 1. Additive and multiplicative operators, unary arithmetic

#### 1.01 pointer +/- integer, integer + pointer, pointer - pointer: result types
```c
int a[4]; int *p; const int *cp; void *v;
typedef __typeof__(p + 1) T1;
typedef __typeof__(1 + p) T2;
typedef __typeof__(p - 1) T3;
typedef __typeof__(a + 1) T4;
typedef __typeof__(p - p) T5;
typedef __typeof__(p - cp) T6;
typedef __typeof__(p + 1u) T7;
typedef __typeof__(p + (char)1) T8;
```
```
(no diagnostics)
```
-pedantic: same.
`--target=aarch64-linux-gnu`: same.
`--target=arm64-apple-macos`: same.
`--target=x86_64-apple-macos`: same.
AST:
```
VarDecl col:5 referenced a 'int[4]'
VarDecl col:16 referenced p 'int *'
VarDecl col:30 referenced cp 'const int *'
VarDecl col:40 v 'void *'
TypedefDecl col:27 T1 'typeof (p + 1)':'int *'
TypedefDecl col:27 T2 'typeof (1 + p)':'int *'
TypedefDecl col:27 T3 'typeof (p - 1)':'int *'
TypedefDecl col:27 T4 'typeof (a + 1)':'int *'
TypedefDecl col:27 T5 'typeof (p - p)':'long'
TypedefDecl col:28 T6 'typeof (p - cp)':'long'
TypedefDecl col:28 T7 'typeof (p + 1U)':'int *'
TypedefDecl col:33 T8 'typeof (p + (char)1)':'int *'
```

#### 1.02 invalid operand combinations on pointers
```c
int *p, *q;
int x1 = sizeof(p + q);
int x2 = sizeof(1 - p);
int x3 = sizeof(p * 2);
int x4 = sizeof(p / 2);
int x5 = sizeof(p % 2);
int x6 = sizeof(p & 1);
int x7 = sizeof(p << 1);
int x8 = sizeof(~p);
int x9 = sizeof(-p);
int x10 = sizeof(+p);
int x11 = sizeof(p + 1.0);
```
```
t.c:2:19: error: invalid operands to binary expression ('int *' and 'int *')  <err_typecheck_invalid_operands:Error>
t.c:3:19: error: invalid operands to binary expression ('int' and 'int *')  <err_typecheck_invalid_operands:Error>
t.c:4:19: error: invalid operands to binary expression ('int *' and 'int')  <err_typecheck_invalid_operands:Error>
t.c:5:19: error: invalid operands to binary expression ('int *' and 'int')  <err_typecheck_invalid_operands:Error>
t.c:6:19: error: invalid operands to binary expression ('int *' and 'int')  <err_typecheck_invalid_operands:Error>
t.c:7:19: error: invalid operands to binary expression ('int *' and 'int')  <err_typecheck_invalid_operands:Error>
t.c:8:19: error: invalid operands to binary expression ('int *' and 'int')  <err_typecheck_invalid_operands:Error>
t.c:9:17: error: invalid argument type 'int *' to unary expression  <err_typecheck_unary_expr:Error>
t.c:10:17: error: invalid argument type 'int *' to unary expression  <err_typecheck_unary_expr:Error>
t.c:11:18: error: invalid argument type 'int *' to unary expression  <err_typecheck_unary_expr:Error>
t.c:12:20: error: invalid operands to binary expression ('int *' and 'double')  <err_typecheck_invalid_operands:Error>
```
-pedantic: same.

#### 1.03 pointer - pointer: incompatible types, qualifiers, void *
```c
int *p; long *l; const int *cp; void *v; char *c; unsigned *u;
int y1 = sizeof(p - l);
int y2 = sizeof(p - cp);
int y3 = sizeof(v - v);
int y4 = sizeof(v + 1);
int y5 = sizeof(c - v);
int y6 = sizeof(p - u);
int y7 = sizeof(1 + v);
int y8 = sizeof(v - 1);
```
```
t.c:2:19: error: 'int *' and 'long *' are not pointers to compatible types  <err_typecheck_sub_ptr_compatible:Error>
t.c:6:19: error: 'char *' and 'void *' are not pointers to compatible types  <err_typecheck_sub_ptr_compatible:Error>
t.c:7:19: error: 'int *' and 'unsigned int *' are not pointers to compatible types  <err_typecheck_sub_ptr_compatible:Error>
```
-pedantic adds:
```
t.c:4:19: warning: arithmetic on pointers to void is a GNU extension [-Wgnu-pointer-arith]  <ext_gnu_void_ptr:Extension>
t.c:5:19: warning: arithmetic on a pointer to void is a GNU extension [-Wgnu-pointer-arith]  <ext_gnu_void_ptr:Extension>
t.c:8:19: warning: arithmetic on a pointer to void is a GNU extension [-Wgnu-pointer-arith]  <ext_gnu_void_ptr:Extension>
t.c:9:19: warning: arithmetic on a pointer to void is a GNU extension [-Wgnu-pointer-arith]  <ext_gnu_void_ptr:Extension>
```
-pedantic-errors makes errors of: `4:19 arithmetic on pointers to void is a GNU extension [-Wgnu-pointer-arith]`; `5:19 arithmetic on a pointer to void is a GNU extension [-Wgnu-pointer-arith]`; `8:19 arithmetic on a pointer to void is a GNU extension [-Wgnu-pointer-arith]`; `9:19 arithmetic on a pointer to void is a GNU extension [-Wgnu-pointer-arith]`

#### 1.04 arithmetic on pointers to functions and to incomplete types
```c
void f(void); void (*fp)(void); struct I *ip; int (*pa)[];
int z1 = sizeof(fp + 1);
int z2 = sizeof(f + 1);
int z3 = sizeof(ip + 1);
int z4 = sizeof(ip - ip);
int z5 = sizeof(fp - fp);
int z6 = sizeof(pa + 1);
int z7 = sizeof(pa - pa);
```
```
t.c:4:20: error: arithmetic on a pointer to an incomplete type 'struct I'  <err_typecheck_arithmetic_incomplete_or_sizeless_type:Error>
t.c:1:40: note: forward declaration of 'struct I'  <note_forward_declaration:Note>
t.c:5:20: error: arithmetic on a pointer to an incomplete type 'struct I'  <err_typecheck_arithmetic_incomplete_or_sizeless_type:Error>
t.c:1:40: note: forward declaration of 'struct I'  <note_forward_declaration:Note>
t.c:7:20: error: arithmetic on a pointer to an incomplete type 'int[]'  <err_typecheck_arithmetic_incomplete_or_sizeless_type:Error>
t.c:8:20: error: arithmetic on a pointer to an incomplete type 'int[]'  <err_typecheck_arithmetic_incomplete_or_sizeless_type:Error>
```
-pedantic adds:
```
t.c:2:20: warning: arithmetic on a pointer to the function type 'void (void)' is a GNU extension [-Wgnu-pointer-arith]  <ext_gnu_ptr_func_arith:Extension>
t.c:3:19: warning: arithmetic on a pointer to the function type 'void (void)' is a GNU extension [-Wgnu-pointer-arith]  <ext_gnu_ptr_func_arith:Extension>
t.c:6:20: warning: arithmetic on pointers to the function type 'void (void)' is a GNU extension [-Wgnu-pointer-arith]  <ext_gnu_ptr_func_arith:Extension>
```
-pedantic-errors makes errors of: `2:20 arithmetic on a pointer to the function type 'void (void)' is a GNU extension [-Wgnu-pointer-arith]`; `3:19 arithmetic on a pointer to the function type 'void (void)' is a GNU extension [-Wgnu-pointer-arith]`; `6:20 arithmetic on pointers to the function type 'void (void)' is a GNU extension [-Wgnu-pointer-arith]`

#### 1.05 non-integer operands of %, <<, &, ~; structs; _Complex
```c
struct S { int m; } s; double d; float f; _Complex double cd; _Bool b;
int w1 = sizeof(d % 2);
int w2 = sizeof(d << 1);
int w3 = sizeof(1 << d);
int w4 = sizeof(d & 1);
int w5 = sizeof(~d);
int w6 = sizeof(s + 1);
int w7 = sizeof(-s);
int w8 = sizeof(!s);
int w9 = sizeof(s * s);
int w10 = sizeof(~cd);
int w11 = sizeof(cd % 2);
typedef __typeof__(~cd) T1;
typedef __typeof__(-b) T2;
typedef __typeof__(f * 2) T3;
typedef __typeof__(cd + 1) T4;
typedef __typeof__(f + 1.0) T5;
```
```
t.c:2:19: error: invalid operands to binary expression ('double' and 'int')  <err_typecheck_invalid_operands:Error>
t.c:3:19: error: invalid operands to binary expression ('double' and 'int')  <err_typecheck_invalid_operands:Error>
t.c:4:19: error: invalid operands to binary expression ('int' and 'double')  <err_typecheck_invalid_operands:Error>
t.c:5:19: error: invalid operands to binary expression ('double' and 'int')  <err_typecheck_invalid_operands:Error>
t.c:6:17: error: invalid argument type 'double' to unary expression  <err_typecheck_unary_expr:Error>
t.c:7:19: error: invalid operands to binary expression ('struct S' and 'int')  <err_typecheck_invalid_operands:Error>
t.c:8:17: error: invalid argument type 'struct S' to unary expression  <err_typecheck_unary_expr:Error>
t.c:9:17: error: invalid argument type 'struct S' to unary expression  <err_typecheck_unary_expr:Error>
t.c:10:19: error: invalid operands to binary expression ('struct S' and 'struct S')  <err_typecheck_invalid_operands:Error>
t.c:12:21: error: invalid operands to binary expression ('_Complex double' and 'int')  <err_typecheck_invalid_operands:Error>
```
-pedantic adds:
```
t.c:11:18: warning: ISO C does not support '~' for complex conjugation of '_Complex double' [-Wpedantic]  <ext_integer_complement_complex:Extension>
t.c:13:20: warning: ISO C does not support '~' for complex conjugation of '_Complex double' [-Wpedantic]  <ext_integer_complement_complex:Extension>
```
-pedantic-errors makes errors of: `11:18 ISO C does not support '~' for complex conjugation of '_Complex double' [-Wpedantic]`; `13:20 ISO C does not support '~' for complex conjugation of '_Complex double' [-Wpedantic]`
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 m 'int'
VarDecl col:21 referenced s 'struct S'
VarDecl col:31 referenced d 'double'
VarDecl col:40 referenced f 'float'
VarDecl col:59 referenced cd '_Complex double'
VarDecl col:69 referenced b '_Bool'
VarDecl col:5 w1 'int' cinit
VarDecl col:5 w2 'int' cinit
VarDecl col:5 w3 'int' cinit
VarDecl col:5 w4 'int' cinit
VarDecl col:5 w5 'int' cinit
VarDecl col:5 w6 'int' cinit
VarDecl col:5 w7 'int' cinit
VarDecl col:5 w8 'int' cinit
VarDecl col:5 w9 'int' cinit
VarDecl col:5 w10 'int' cinit
VarDecl col:5 w11 'int' cinit
TypedefDecl col:25 T1 'typeof (~cd)':'_Complex double'
TypedefDecl col:24 T2 'typeof (-b)':'int'
TypedefDecl col:27 T3 'typeof (f * 2)':'float'
TypedefDecl col:28 T4 'typeof (cd + 1)':'_Complex double'
TypedefDecl col:29 T5 'typeof (f + 1.)':'double'
```

#### 1.06 unary - / + / ! / ~ result types and integer promotions
```c
char c; unsigned short us; _Bool b; float f; int *p; enum E { X } e;
typedef __typeof__(-c) T1;
typedef __typeof__(+us) T2;
typedef __typeof__(!p) T3;
typedef __typeof__(!f) T4;
typedef __typeof__(~b) T5;
typedef __typeof__(-e) T6;
typedef __typeof__(c << 1L) T7;
typedef __typeof__(1 << c) T8;
```
```
(no diagnostics)
```
-pedantic: same.
AST:
```
VarDecl col:6 referenced c 'char'
VarDecl col:24 referenced us 'unsigned short'
VarDecl col:34 referenced b '_Bool'
VarDecl col:43 referenced f 'float'
VarDecl col:51 referenced p 'int *'
EnumDecl col:59 E
  EnumConstantDecl col:63 X 'int'
VarDecl col:67 referenced e 'enum E'
TypedefDecl col:24 T1 'typeof (-c)':'int'
TypedefDecl col:25 T2 'typeof (+us)':'int'
TypedefDecl col:24 T3 'typeof (!p)':'int'
TypedefDecl col:24 T4 'typeof (!f)':'int'
TypedefDecl col:24 T5 'typeof (~b)':'int'
TypedefDecl col:24 T6 'typeof (-e)':'unsigned int'
TypedefDecl col:29 T7 'typeof (c << 1L)':'int'
TypedefDecl col:28 T8 'typeof (1 << c)':'int'
```

### 2. Relational, equality, logical and conditional operators

#### 2.01 equality and relational comparisons of pointers
```c
int *p; long *l; void *v; const int *cp; void (*fp)(void); void (*gp)(int); int i; float f; struct I *ip;
int c1 = sizeof(p == l);
int c2 = sizeof(p < l);
int c3 = sizeof(p == v);
int c4 = sizeof(p < v);
int c5 = sizeof(p == cp);
int c6 = sizeof(p <= cp);
int c7 = sizeof(fp == v);
int c8 = sizeof(fp < gp);
int c9 = sizeof(fp == gp);
int c10 = sizeof(fp < fp);
int c11 = sizeof(v < fp);
int c12 = sizeof(ip < v);
int c13 = sizeof(p == f);
```
```
t.c:2:19: warning: comparison of distinct pointer types ('int *' and 'long *') [-Wcompare-distinct-pointer-types]  <ext_typecheck_comparison_of_distinct_pointers:ExtWarn>
t.c:3:19: warning: comparison of distinct pointer types ('int *' and 'long *') [-Wcompare-distinct-pointer-types]  <ext_typecheck_comparison_of_distinct_pointers:ExtWarn>
t.c:5:19: warning: comparison of distinct pointer types ('int *' and 'void *') [-Wcompare-distinct-pointer-types]  <ext_typecheck_comparison_of_distinct_pointers:ExtWarn>
t.c:9:20: warning: ordered comparison of function pointers ('void (*)(void)' and 'void (*)(int)') [-Wordered-compare-function-pointers]  <ext_typecheck_ordered_comparison_of_function_pointers:ExtWarn>
t.c:9:20: warning: comparison of distinct pointer types ('void (*)(void)' and 'void (*)(int)') [-Wcompare-distinct-pointer-types]  <ext_typecheck_comparison_of_distinct_pointers:ExtWarn>
t.c:10:20: warning: comparison of distinct pointer types ('void (*)(void)' and 'void (*)(int)') [-Wcompare-distinct-pointer-types]  <ext_typecheck_comparison_of_distinct_pointers:ExtWarn>
t.c:11:21: warning: ordered comparison of function pointers ('void (*)(void)' and 'void (*)(void)') [-Wordered-compare-function-pointers]  <ext_typecheck_ordered_comparison_of_function_pointers:ExtWarn>
t.c:12:20: warning: comparison of distinct pointer types ('void *' and 'void (*)(void)') [-Wcompare-distinct-pointer-types]  <ext_typecheck_comparison_of_distinct_pointers:ExtWarn>
t.c:13:21: warning: comparison of distinct pointer types ('struct I *' and 'void *') [-Wcompare-distinct-pointer-types]  <ext_typecheck_comparison_of_distinct_pointers:ExtWarn>
t.c:14:20: error: invalid operands to binary expression ('int *' and 'float')  <err_typecheck_invalid_operands:Error>
```
-pedantic adds:
```
t.c:8:20: warning: equality comparison between function pointer and void pointer ('void (*)(void)' and 'void *') [-Wpedantic]  <ext_typecheck_comparison_of_fptr_to_void:Extension>
```
-pedantic-errors makes errors of: `2:19 comparison of distinct pointer types ('int *' and 'long *') [-Wcompare-distinct-pointer-types]`; `3:19 comparison of distinct pointer types ('int *' and 'long *') [-Wcompare-distinct-pointer-types]`; `5:19 comparison of distinct pointer types ('int *' and 'void *') [-Wcompare-distinct-pointer-types]`; `8:20 equality comparison between function pointer and void pointer ('void (*)(void)' and 'void *') [-Wpedantic]`; `9:20 ordered comparison of function pointers ('void (*)(void)' and 'void (*)(int)') [-Wordered-compare-function-pointers]`; `9:20 comparison of distinct pointer types ('void (*)(void)' and 'void (*)(int)') [-Wcompare-distinct-pointer-types]`; `10:20 comparison of distinct pointer types ('void (*)(void)' and 'void (*)(int)') [-Wcompare-distinct-pointer-types]`; `11:21 ordered comparison of function pointers ('void (*)(void)' and 'void (*)(void)') [-Wordered-compare-function-pointers]`; `12:20 comparison of distinct pointer types ('void *' and 'void (*)(void)') [-Wcompare-distinct-pointer-types]`; `13:21 comparison of distinct pointer types ('struct I *' and 'void *') [-Wcompare-distinct-pointer-types]`

#### 2.02 comparisons of pointers with integers and null pointer constants
```c
int *p; int i; void (*fp)(void); char c;
int d1 = sizeof(p == 0);
int d2 = sizeof(p == 1);
int d3 = sizeof(p < 0);
int d4 = sizeof(p < i);
int d5 = sizeof(p == i);
int d6 = sizeof(0 > p);
int d7 = sizeof(p == (void *)0);
int d8 = sizeof(fp == (void *)0);
int d9 = sizeof(fp == 0);
int d10 = sizeof(p == '\0');
int d11 = sizeof(p == 0L);
int d12 = sizeof(p == (1 - 1));
int d13 = sizeof(p == (char)0);
int d14 = sizeof(fp < 0);
```
```
t.c:3:19: warning: comparison between pointer and integer ('int *' and 'int') [-Wpointer-integer-compare]  <ext_typecheck_comparison_of_pointer_integer:ExtWarn>
t.c:5:19: warning: ordered comparison between pointer and integer ('int *' and 'int')  <ext_typecheck_ordered_comparison_of_pointer_integer:ExtWarn>
t.c:6:19: warning: comparison between pointer and integer ('int *' and 'int') [-Wpointer-integer-compare]  <ext_typecheck_comparison_of_pointer_integer:ExtWarn>
t.c:11:23: warning: comparing a pointer to a null character constant; did you mean to compare to (void *)0? [-Wpointer-compare]  <warn_pointer_compare:Warning>
      fix-it:{11:23-11:27}:"NULL"
t.c:14:23: warning: comparing a pointer to a null character constant; did you mean to compare to (void *)0? [-Wpointer-compare]  <warn_pointer_compare:Warning>
      fix-it:{14:23-14:24}:"NULL"
```
-pedantic adds:
```
t.c:4:19: warning: ordered comparison between pointer and zero ('int *' and 'int') is an extension [-Wpedantic]  <ext_typecheck_ordered_comparison_of_pointer_and_zero:Extension>
t.c:7:19: warning: ordered comparison between pointer and zero ('int' and 'int *') is an extension [-Wpedantic]  <ext_typecheck_ordered_comparison_of_pointer_and_zero:Extension>
t.c:15:21: warning: ordered comparison between pointer and zero ('void (*)(void)' and 'int') is an extension [-Wpedantic]  <ext_typecheck_ordered_comparison_of_pointer_and_zero:Extension>
```
-pedantic-errors makes errors of: `3:19 comparison between pointer and integer ('int *' and 'int') [-Wpointer-integer-compare]`; `4:19 ordered comparison between pointer and zero ('int *' and 'int') is an extension [-Wpedantic]`; `6:19 comparison between pointer and integer ('int *' and 'int') [-Wpointer-integer-compare]`; `7:19 ordered comparison between pointer and zero ('int' and 'int *') is an extension [-Wpedantic]`; `15:21 ordered comparison between pointer and zero ('void (*)(void)' and 'int') is an extension [-Wpedantic]`

#### 2.03 comparison result types; comparisons of structs
```c
struct S { int m; } s; int *p; double d;
typedef __typeof__(p == p) T1;
typedef __typeof__(d < 1) T2;
typedef __typeof__(1 && p) T3;
int e1 = sizeof(s == s);
int e2 = sizeof(s < 1);
int e3 = sizeof(s && 1);
int e4 = sizeof(1 || s);
int e5 = sizeof(d && p);
```
```
t.c:5:19: error: invalid operands to binary expression ('struct S' and 'struct S')  <err_typecheck_invalid_operands:Error>
t.c:6:19: error: invalid operands to binary expression ('struct S' and 'int')  <err_typecheck_invalid_operands:Error>
t.c:7:19: error: invalid operands to binary expression ('struct S' and 'int')  <err_typecheck_invalid_operands:Error>
t.c:8:19: error: invalid operands to binary expression ('int' and 'struct S')  <err_typecheck_invalid_operands:Error>
```
-pedantic: same.
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 m 'int'
VarDecl col:21 referenced s 'struct S'
VarDecl col:29 referenced p 'int *'
VarDecl col:39 referenced d 'double'
TypedefDecl col:28 T1 'typeof (p == p)':'int'
TypedefDecl col:27 T2 'typeof (d < 1)':'int'
TypedefDecl col:28 T3 'typeof (1 && p)':'int'
VarDecl col:5 e1 'int' cinit
VarDecl col:5 e2 'int' cinit
VarDecl col:5 e3 'int' cinit
VarDecl col:5 e4 'int' cinit
VarDecl col:5 e5 'int' cinit
```

#### 2.04 conditional operator: operand types
```c
struct S { int m; } s; struct T { int m; } t; int i; int *p; long *l; void *v; const int *cp; volatile int *vp; void (*fp)(void); void (*gp)(int); double d; const void *cv;
typedef __typeof__(i ? p : v) T1;
typedef __typeof__(i ? p : cp) T2;
typedef __typeof__(i ? p : 0) T3;
typedef __typeof__(i ? cp : v) T4;
typedef __typeof__(i ? cp : vp) T5;
typedef __typeof__(i ? fp : 0) T6;
typedef __typeof__(i ? 1 : d) T7;
typedef __typeof__(i ? s : s) T8;
typedef __typeof__(i ? (void)0 : (void)1) T9;
typedef __typeof__(i ? p : (void *)0) T10;
typedef __typeof__(i ? fp : (void *)0) T11;
typedef __typeof__(i ? cv : p) T12;
```
```
(no diagnostics)
```
-pedantic: same.
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 m 'int'
VarDecl col:21 referenced s 'struct S'
RecordDecl col:31 struct T definition
  FieldDecl col:39 m 'int'
VarDecl col:44 t 'struct T'
VarDecl col:51 referenced i 'int'
VarDecl col:59 referenced p 'int *'
VarDecl col:68 l 'long *'
VarDecl col:77 referenced v 'void *'
VarDecl col:91 referenced cp 'const int *'
VarDecl col:109 referenced vp 'volatile int *'
VarDecl col:120 referenced fp 'void (*)(void)'
VarDecl col:138 gp 'void (*)(int)'
VarDecl col:155 referenced d 'double'
VarDecl col:170 referenced cv 'const void *'
TypedefDecl col:31 T1 'typeof (i ? p : v)':'void *'
TypedefDecl col:32 T2 'typeof (i ? p : cp)':'const int *'
TypedefDecl col:31 T3 'typeof (i ? p : 0)':'int *'
TypedefDecl col:32 T4 'typeof (i ? cp : v)':'const void *'
TypedefDecl col:33 T5 'typeof (i ? cp : vp)':'const volatile int *'
TypedefDecl col:32 T6 'typeof (i ? fp : 0)':'void (*)(void)'
TypedefDecl col:31 T7 'typeof (i ? 1 : d)':'double'
TypedefDecl col:31 T8 'typeof (i ? s : s)':'struct S'
TypedefDecl col:43 T9 'typeof (i ? (void)0 : (void)1)':'void'
TypedefDecl col:39 T10 'typeof (i ? p : (void *)0)':'int *'
TypedefDecl col:40 T11 'typeof (i ? fp : (void *)0)':'void (*)(void)'
TypedefDecl col:32 T12 'typeof (i ? cv : p)':'const void *'
```

#### 2.05 conditional operator: mismatches
```c
struct S { int m; } s; struct T { int m; } t; int i; int *p; long *l; void *v; void (*fp)(void); void (*gp)(int);
int f1 = sizeof(i ? s : 1);
int f2 = sizeof(i ? s : t);
int f3 = sizeof(i ? p : l);
int f4 = sizeof(i ? p : 1);
int f5 = sizeof(i ? 1 : p);
int f6 = sizeof(s ? 1 : 2);
int f7 = sizeof(i ? (void)0 : 1);
int f8 = sizeof(i ? fp : gp);
int f9 = sizeof(i ? fp : v);
int f10 = sizeof(i ? p : i);
typedef __typeof__(i ? p : l) T3;
typedef __typeof__(i ? p : 1) T4;
typedef __typeof__(i ? fp : gp) T8;
typedef __typeof__(i ? fp : v) T9;
typedef __typeof__(i ? (void)0 : 1) T7;
```
```
t.c:2:19: error: incompatible operand types ('struct S' and 'int')  <err_typecheck_cond_incompatible_operands:Error>
t.c:3:19: error: incompatible operand types ('struct S' and 'struct T')  <err_typecheck_cond_incompatible_operands:Error>
t.c:4:19: warning: pointer type mismatch ('int *' and 'long *') [-Wpointer-type-mismatch]  <ext_typecheck_cond_incompatible_pointers:ExtWarn>
t.c:5:19: warning: pointer/integer type mismatch in conditional expression ('int *' and 'int') [-Wconditional-type-mismatch]  <ext_typecheck_cond_pointer_integer_mismatch:ExtWarn>
t.c:6:19: warning: pointer/integer type mismatch in conditional expression ('int' and 'int *') [-Wconditional-type-mismatch]  <ext_typecheck_cond_pointer_integer_mismatch:ExtWarn>
t.c:7:19: error: used type 'struct S' where arithmetic or pointer type is required  <err_typecheck_cond_expect_scalar:Error>
t.c:9:19: warning: pointer type mismatch ('void (*)(void)' and 'void (*)(int)') [-Wpointer-type-mismatch]  <ext_typecheck_cond_incompatible_pointers:ExtWarn>
t.c:10:19: warning: pointer type mismatch ('void (*)(void)' and 'void *') [-Wpointer-type-mismatch]  <ext_typecheck_cond_incompatible_pointers:ExtWarn>
t.c:11:20: warning: pointer/integer type mismatch in conditional expression ('int *' and 'int') [-Wconditional-type-mismatch]  <ext_typecheck_cond_pointer_integer_mismatch:ExtWarn>
t.c:12:22: warning: pointer type mismatch ('int *' and 'long *') [-Wpointer-type-mismatch]  <ext_typecheck_cond_incompatible_pointers:ExtWarn>
t.c:13:22: warning: pointer/integer type mismatch in conditional expression ('int *' and 'int') [-Wconditional-type-mismatch]  <ext_typecheck_cond_pointer_integer_mismatch:ExtWarn>
t.c:14:22: warning: pointer type mismatch ('void (*)(void)' and 'void (*)(int)') [-Wpointer-type-mismatch]  <ext_typecheck_cond_incompatible_pointers:ExtWarn>
t.c:15:22: warning: pointer type mismatch ('void (*)(void)' and 'void *') [-Wpointer-type-mismatch]  <ext_typecheck_cond_incompatible_pointers:ExtWarn>
```
-pedantic adds:
```
t.c:8:21: warning: C99 forbids conditional expressions with only one void side [-Wpedantic]  <ext_typecheck_cond_one_void:Extension>
t.c:8:16: warning: invalid application of 'sizeof' to a void type [-Wpointer-arith]  <ext_sizeof_alignof_void_type:Extension>
t.c:16:24: warning: C99 forbids conditional expressions with only one void side [-Wpedantic]  <ext_typecheck_cond_one_void:Extension>
```
-pedantic-errors makes errors of: `4:19 pointer type mismatch ('int *' and 'long *') [-Wpointer-type-mismatch]`; `5:19 pointer/integer type mismatch in conditional expression ('int *' and 'int') [-Wconditional-type-mismatch]`; `6:19 pointer/integer type mismatch in conditional expression ('int' and 'int *') [-Wconditional-type-mismatch]`; `8:21 C99 forbids conditional expressions with only one void side [-Wpedantic]`; `8:16 invalid application of 'sizeof' to a void type [-Wpointer-arith]`; `9:19 pointer type mismatch ('void (*)(void)' and 'void (*)(int)') [-Wpointer-type-mismatch]`; `10:19 pointer type mismatch ('void (*)(void)' and 'void *') [-Wpointer-type-mismatch]`; `11:20 pointer/integer type mismatch in conditional expression ('int *' and 'int') [-Wconditional-type-mismatch]`; `12:22 pointer type mismatch ('int *' and 'long *') [-Wpointer-type-mismatch]`; `13:22 pointer/integer type mismatch in conditional expression ('int *' and 'int') [-Wconditional-type-mismatch]`; `14:22 pointer type mismatch ('void (*)(void)' and 'void (*)(int)') [-Wpointer-type-mismatch]`; `15:22 pointer type mismatch ('void (*)(void)' and 'void *') [-Wpointer-type-mismatch]`; `16:24 C99 forbids conditional expressions with only one void side [-Wpedantic]`
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 m 'int'
VarDecl col:21 referenced s 'struct S'
RecordDecl col:31 struct T definition
  FieldDecl col:39 m 'int'
VarDecl col:44 referenced t 'struct T'
VarDecl col:51 referenced i 'int'
VarDecl col:59 referenced p 'int *'
VarDecl col:68 referenced l 'long *'
VarDecl col:77 referenced v 'void *'
VarDecl col:87 referenced fp 'void (*)(void)'
VarDecl col:105 referenced gp 'void (*)(int)'
VarDecl col:5 f1 'int' cinit
VarDecl col:5 f2 'int' cinit
VarDecl col:5 f3 'int' cinit
VarDecl col:5 f4 'int' cinit
VarDecl col:5 f5 'int' cinit
VarDecl col:5 f6 'int' cinit
VarDecl col:5 f7 'int' cinit
VarDecl col:5 f8 'int' cinit
VarDecl col:5 f9 'int' cinit
VarDecl col:5 f10 'int' cinit
TypedefDecl col:31 T3 'typeof (i ? p : l)':'void *'
TypedefDecl col:31 T4 'typeof (i ? p : 1)':'int *'
TypedefDecl col:33 T8 'typeof (i ? fp : gp)':'void *'
TypedefDecl col:32 T9 'typeof (i ? fp : v)':'void *'
TypedefDecl col:37 T7 'typeof (i ? (void)0 : 1)':'void'
```

#### 2.06 GNU conditional with omitted middle operand; conditional as lvalue
```c
int i, j; int *p;
int g1 = sizeof(i ?: 2);
typedef __typeof__(p ?: 0) T1;
int g2 = sizeof((i ? i : j) = 1);
int g3 = 1 ?: 2;
```
```
t.c:4:29: error: expression is not assignable  <err_typecheck_expression_not_modifiable_lvalue:Error>
```
-pedantic adds:
```
t.c:2:20: warning: use of GNU ?: conditional expression extension, omitting middle operand [-Wgnu-conditional-omitted-operand]  <ext_gnu_conditional_expr:Extension>
t.c:3:23: warning: use of GNU ?: conditional expression extension, omitting middle operand [-Wgnu-conditional-omitted-operand]  <ext_gnu_conditional_expr:Extension>
t.c:5:13: warning: use of GNU ?: conditional expression extension, omitting middle operand [-Wgnu-conditional-omitted-operand]  <ext_gnu_conditional_expr:Extension>
```
-pedantic-errors makes errors of: `2:20 use of GNU ?: conditional expression extension, omitting middle operand [-Wgnu-conditional-omitted-operand]`; `3:23 use of GNU ?: conditional expression extension, omitting middle operand [-Wgnu-conditional-omitted-operand]`; `5:13 use of GNU ?: conditional expression extension, omitting middle operand [-Wgnu-conditional-omitted-operand]`
AST:
```
VarDecl col:5 referenced i 'int'
VarDecl col:8 referenced j 'int'
VarDecl col:16 referenced p 'int *'
VarDecl col:5 g1 'int' cinit
TypedefDecl col:28 T1 'typeof (p ?: 0)':'int *'
VarDecl col:5 g2 'int' cinit
VarDecl col:5 g3 'int' cinit
```

### 3. Identifiers, unary & and *, member access

#### 3.01 undeclared identifiers and Clang's typo correction (names, keywords)
```c
int foo; int count; struct S { int m; } s; typedef int Tint;
int u1 = sizeof(fooo);
int u2 = sizeof(fo);
int u3 = sizeof(Foo);
int u4 = sizeof(xyz);
int u5 = sizeof(counte);
int u6 = sizeof(cnt);
int u7 = sizeof(intt);
int u8 = sizeof(Tint);
int u9 = sizeof(Tint + 1);
int u10 = sizeof(sizeoff);
int u11 = sizeof(a);
```
```
t.c:2:17: error: use of undeclared identifier 'fooo'; did you mean 'foo'?  <err_undeclared_var_use_suggest:Error>
      fix-it:{2:17-2:21}:"foo"
t.c:1:5: note: 'foo' declared here  <note_previous_decl:Note>
t.c:3:17: error: use of undeclared identifier 'fo'  <err_undeclared_var_use:Error>
t.c:4:17: error: use of undeclared identifier 'Foo'; did you mean 'foo'?  <err_undeclared_var_use_suggest:Error>
      fix-it:{4:17-4:20}:"foo"
t.c:1:5: note: 'foo' declared here  <note_previous_decl:Note>
t.c:5:17: error: use of undeclared identifier 'xyz'  <err_undeclared_var_use:Error>
t.c:6:17: error: use of undeclared identifier 'counte'; did you mean 'count'?  <err_undeclared_var_use_suggest:Error>
      fix-it:{6:17-6:23}:"count"
t.c:1:14: note: 'count' declared here  <note_previous_decl:Note>
t.c:7:17: error: use of undeclared identifier 'cnt'; did you mean 'int'?  <err_undeclared_var_use_suggest:Error>
      fix-it:{7:17-7:20}:"int"
t.c:7:16: error: reference to overloaded function could not be resolved; did you mean to call it?  <err_ovl_unresolvable:Error>
t.c:8:17: error: use of undeclared identifier 'intt'; did you mean 'int'?  <err_undeclared_var_use_suggest:Error>
      fix-it:{8:17-8:21}:"int"
t.c:8:16: error: reference to overloaded function could not be resolved; did you mean to call it?  <err_ovl_unresolvable:Error>
t.c:10:22: error: expected ')'  <err_expected:Error>
t.c:10:16: note: to match this '('  <note_matching:Note>
t.c:11:18: error: use of undeclared identifier 'sizeoff'; did you mean 'sizeof'?  <err_undeclared_var_use_suggest:Error>
      fix-it:{11:18-11:25}:"sizeof"
t.c:11:17: error: reference to overloaded function could not be resolved; did you mean to call it?  <err_ovl_unresolvable:Error>
t.c:12:18: error: use of undeclared identifier 'a'  <err_undeclared_var_use:Error>
```
-pedantic: same.

#### 3.02 typo correction: edit-distance limits
```c
int abcdefgh; int ab; int x1y2z3;
int v1 = sizeof(abcdefgX);
int v2 = sizeof(abcdeXYh);
int v3 = sizeof(abcXYZgh);
int v4 = sizeof(aX);
int v5 = sizeof(Xb);
int v6 = sizeof(XY);
int v7 = sizeof(x1y2z);
int v8 = sizeof(x1y2);
int v9 = sizeof(abcdefghij);
```
```
t.c:2:17: error: use of undeclared identifier 'abcdefgX'; did you mean 'abcdefgh'?  <err_undeclared_var_use_suggest:Error>
      fix-it:{2:17-2:25}:"abcdefgh"
t.c:1:5: note: 'abcdefgh' declared here  <note_previous_decl:Note>
t.c:3:17: error: use of undeclared identifier 'abcdeXYh'; did you mean 'abcdefgh'?  <err_undeclared_var_use_suggest:Error>
      fix-it:{3:17-3:25}:"abcdefgh"
t.c:1:5: note: 'abcdefgh' declared here  <note_previous_decl:Note>
t.c:4:17: error: use of undeclared identifier 'abcXYZgh'; did you mean 'abcdefgh'?  <err_undeclared_var_use_suggest:Error>
      fix-it:{4:17-4:25}:"abcdefgh"
t.c:1:5: note: 'abcdefgh' declared here  <note_previous_decl:Note>
t.c:5:17: error: use of undeclared identifier 'aX'  <err_undeclared_var_use:Error>
t.c:6:17: error: use of undeclared identifier 'Xb'  <err_undeclared_var_use:Error>
t.c:7:17: error: use of undeclared identifier 'XY'  <err_undeclared_var_use:Error>
t.c:8:17: error: use of undeclared identifier 'x1y2z'; did you mean 'x1y2z3'?  <err_undeclared_var_use_suggest:Error>
      fix-it:{8:17-8:22}:"x1y2z3"
t.c:1:27: note: 'x1y2z3' declared here  <note_previous_decl:Note>
t.c:9:17: error: use of undeclared identifier 'x1y2'  <err_undeclared_var_use:Error>
t.c:10:17: error: use of undeclared identifier 'abcdefghij'; did you mean 'abcdefgh'?  <err_undeclared_var_use_suggest:Error>
      fix-it:{10:17-10:27}:"abcdefgh"
t.c:1:5: note: 'abcdefgh' declared here  <note_previous_decl:Note>
```
-pedantic: same.

#### 3.03 typo correction does not fire after the 1st? (several typos of one name, a typo used twice)
```c
int counter;
int w1 = sizeof(countr);
int w2 = sizeof(countr);
int w3 = sizeof(countr + countr);
```
```
t.c:2:17: error: use of undeclared identifier 'countr'; did you mean 'counter'?  <err_undeclared_var_use_suggest:Error>
      fix-it:{2:17-2:23}:"counter"
t.c:1:5: note: 'counter' declared here  <note_previous_decl:Note>
t.c:3:17: error: use of undeclared identifier 'countr'; did you mean 'counter'?  <err_undeclared_var_use_suggest:Error>
      fix-it:{3:17-3:23}:"counter"
t.c:1:5: note: 'counter' declared here  <note_previous_decl:Note>
t.c:4:17: error: use of undeclared identifier 'countr'; did you mean 'counter'?  <err_undeclared_var_use_suggest:Error>
      fix-it:{4:17-4:23}:"counter"
t.c:1:5: note: 'counter' declared here  <note_previous_decl:Note>
t.c:4:26: error: use of undeclared identifier 'countr'; did you mean 'counter'?  <err_undeclared_var_use_suggest:Error>
      fix-it:{4:26-4:32}:"counter"
t.c:1:5: note: 'counter' declared here  <note_previous_decl:Note>
```
-pedantic: same.

#### 3.04 a typedef name, a tag, an enumerator, a function where an expression is expected
```c
typedef int T; struct S { int m; }; enum E { A }; int f(void);
int x1 = sizeof(T + 1);
int x2 = S;
int x3 = sizeof(struct S + 1);
int x4 = A;
int x5 = sizeof(f);
int x6 = sizeof f;
typedef __typeof__(f) T6;
typedef __typeof__(&f) T7;
typedef __typeof__(*f) T8;
```
```
t.c:2:19: error: expected ')'  <err_expected:Error>
t.c:2:16: note: to match this '('  <note_matching:Note>
t.c:3:10: error: use of undeclared identifier 'S'  <err_undeclared_var_use:Error>
t.c:4:26: error: expected ')'  <err_expected:Error>
t.c:4:16: note: to match this '('  <note_matching:Note>
```
-pedantic adds:
```
t.c:6:16: warning: invalid application of 'sizeof' to a function type [-Wpointer-arith]  <ext_sizeof_alignof_function_type:Extension>
t.c:7:17: warning: invalid application of 'sizeof' to a function type [-Wpointer-arith]  <ext_sizeof_alignof_function_type:Extension>
```
-pedantic-errors makes errors of: `6:16 invalid application of 'sizeof' to a function type [-Wpointer-arith]`; `7:17 invalid application of 'sizeof' to a function type [-Wpointer-arith]`

#### 3.05 address-of: bit-field, rvalue, register parameter in a prototype bound
```c
struct B { int bf : 3; int m; } b; int i; int a[3]; struct B g(void); int *p;
int u1 = sizeof(&b.bf);
int u2 = sizeof(&1);
int u3 = sizeof(&(i + 1));
int u4 = sizeof(&g().m);
int u5 = sizeof(&(int)i);
int u6 = sizeof(&p++);
int u7 = sizeof(&(i ? i : i));
int u8 = sizeof(&g());
int u9 = sizeof(&"abc");
int u10 = sizeof(&(i, i));
int u11 = sizeof(&a);
void h(register int r, int (*q)[sizeof(&r)]);
```
```
t.c:2:17: error: address of bit-field requested  <err_typecheck_address_of:Error>
t.c:3:17: error: cannot take the address of an rvalue of type 'int'  <err_typecheck_invalid_lvalue_addrof:Error>
t.c:4:17: error: cannot take the address of an rvalue of type 'int'  <err_typecheck_invalid_lvalue_addrof:Error>
t.c:5:17: error: cannot take the address of an rvalue of type 'int'  <err_typecheck_invalid_lvalue_addrof:Error>
t.c:6:17: error: cannot take the address of an rvalue of type 'int'  <err_typecheck_invalid_lvalue_addrof:Error>
t.c:7:17: error: cannot take the address of an rvalue of type 'int *'  <err_typecheck_invalid_lvalue_addrof:Error>
t.c:8:17: error: cannot take the address of an rvalue of type 'int'  <err_typecheck_invalid_lvalue_addrof:Error>
t.c:9:17: error: cannot take the address of an rvalue of type 'struct B'  <err_typecheck_invalid_lvalue_addrof:Error>
t.c:11:18: error: cannot take the address of an rvalue of type 'int'  <err_typecheck_invalid_lvalue_addrof:Error>
t.c:13:40: error: address of register variable requested  <err_typecheck_address_of:Error>
```
-pedantic: same.

#### 3.06 address-of and indirection: result types
```c
int a[3]; int (*pa)[3]; void f(void); void *v; int *p; const int ci; struct S { int m[2]; } s;
typedef __typeof__(&a) T1;
typedef __typeof__(&a[0]) T2;
typedef __typeof__(*pa) T3;
typedef __typeof__(&f) T4;
typedef __typeof__(*f) T5;
typedef __typeof__(**f) T6;
typedef __typeof__(&*v) T7;
typedef __typeof__(&*p) T8;
typedef __typeof__(&ci) T9;
typedef __typeof__(&s.m) T10;
typedef __typeof__(&"ab") T11;
typedef __typeof__(*"ab") T12;
```
```
(no diagnostics)
```
-pedantic: same.
AST:
```
VarDecl col:5 referenced a 'int[3]'
VarDecl col:17 referenced pa 'int (*)[3]'
FunctionDecl col:30 referenced f 'void (void)'
VarDecl col:45 referenced v 'void *'
VarDecl col:53 referenced p 'int *'
VarDecl col:66 referenced ci 'const int'
RecordDecl col:77 struct S definition
  FieldDecl col:85 referenced m 'int[2]'
VarDecl col:93 referenced s 'struct S'
TypedefDecl col:24 T1 'typeof (&a)':'int (*)[3]'
TypedefDecl col:27 T2 'typeof (&a[0])':'int *'
TypedefDecl col:25 T3 'typeof (*pa)':'int[3]'
TypedefDecl col:24 T4 'typeof (&f)':'void (*)(void)'
TypedefDecl col:24 T5 'typeof (*f)':'void (void)'
TypedefDecl col:25 T6 'typeof (**f)':'void (void)'
TypedefDecl col:25 T7 'typeof (&*v)':'void *'
TypedefDecl col:25 T8 'typeof (&*p)':'int *'
TypedefDecl col:25 T9 'typeof (&ci)':'const int *'
TypedefDecl col:26 T10 'typeof (&s.m)':'int (*)[2]'
TypedefDecl col:27 T11 'typeof (&"ab")':'char (*)[3]'
TypedefDecl col:27 T12 'typeof (*"ab")':'char'
```

#### 3.07 indirection: void *, non-pointers, incomplete
```c
void *v; int i; struct I *ip; struct S { int m; } s; double d; const void *cv;
int k1 = sizeof(*v);
int k2 = sizeof(*i);
int k3 = sizeof(*ip);
int k4 = sizeof(*s);
int k5 = sizeof(*d);
int k6 = sizeof(&*v);
int k7 = sizeof(*cv);
int k8 = sizeof(*0);
typedef __typeof__(*v) T1;
typedef __typeof__(*ip) T2;
```
```
t.c:3:17: error: indirection requires pointer operand ('int' invalid)  <err_typecheck_indirection_requires_pointer:Error>
t.c:4:16: error: invalid application of 'sizeof' to an incomplete type 'struct I'  <err_sizeof_alignof_incomplete_or_sizeless_type:Error>
t.c:1:24: note: forward declaration of 'struct I'  <note_forward_declaration:Note>
t.c:5:17: error: indirection requires pointer operand ('struct S' invalid)  <err_typecheck_indirection_requires_pointer:Error>
t.c:6:17: error: indirection requires pointer operand ('double' invalid)  <err_typecheck_indirection_requires_pointer:Error>
t.c:9:17: error: indirection requires pointer operand ('int' invalid)  <err_typecheck_indirection_requires_pointer:Error>
```
-pedantic adds:
```
t.c:2:16: warning: invalid application of 'sizeof' to a void type [-Wpointer-arith]  <ext_sizeof_alignof_void_type:Extension>
t.c:8:16: warning: invalid application of 'sizeof' to a void type [-Wpointer-arith]  <ext_sizeof_alignof_void_type:Extension>
```
-pedantic-errors makes errors of: `2:16 invalid application of 'sizeof' to a void type [-Wpointer-arith]`; `8:16 invalid application of 'sizeof' to a void type [-Wpointer-arith]`

#### 3.08 member access errors: unknown member (typo correction), . on a pointer, -> on a struct, non-records, incomplete
```c
struct S { int a; int bar; } s, *ps; int i; int *p; struct I *ip; union U { int x; } u;
int m1 = sizeof(s.b);
int m2 = sizeof(s.baz);
int m3 = sizeof(ps.a);
int m4 = sizeof(s->a);
int m5 = sizeof(i.a);
int m6 = sizeof(i->a);
int m7 = sizeof(ip->a);
int m8 = sizeof(p->a);
int m9 = sizeof(u.y);
int m10 = sizeof(ps->Bar);
int m11 = sizeof((*ps).a.b);
```
```
t.c:2:19: error: no member named 'b' in 'struct S'  <err_no_member:Error>
t.c:3:19: error: no member named 'baz' in 'struct S'; did you mean 'bar'?  <err_no_member_suggest:Error>
      fix-it:{3:19-3:22}:"bar"
t.c:1:23: note: 'bar' declared here  <note_previous_decl:Note>
t.c:4:19: error: member reference type 'struct S *' is a pointer; did you mean to use '->'?  <err_typecheck_member_reference_suggestion:Error>
      fix-it:{4:19-4:20}:"->"
t.c:5:18: error: member reference type 'struct S' is not a pointer; did you mean to use '.'?  <err_typecheck_member_reference_suggestion:Error>
      fix-it:{5:18-5:20}:"."
t.c:6:18: error: member reference base type 'int' is not a structure or union  <err_typecheck_member_reference_struct_union:Error>
t.c:7:20: error: member reference type 'int' is not a pointer  <err_typecheck_member_reference_arrow:Error>
t.c:8:19: error: incomplete definition of type 'struct I'  <err_typecheck_incomplete_tag:Error>
t.c:1:60: note: forward declaration of 'struct I'  <note_forward_declaration:Note>
t.c:9:18: error: member reference base type 'int' is not a structure or union  <err_typecheck_member_reference_struct_union:Error>
t.c:10:19: error: no member named 'y' in 'union U'  <err_no_member:Error>
t.c:11:22: error: no member named 'Bar' in 'struct S'; did you mean 'bar'?  <err_no_member_suggest:Error>
      fix-it:{11:22-11:25}:"bar"
t.c:1:23: note: 'bar' declared here  <note_previous_decl:Note>
t.c:12:25: error: member reference base type 'int' is not a structure or union  <err_typecheck_member_reference_struct_union:Error>
```
-pedantic: same.

#### 3.09 member access: result types and value categories (qualifiers, rvalue struct, array member, anonymous members)
```c
struct S { int a; const int c; int arr[3]; struct { int x; }; union { int y; float z; }; } s; const struct S cs; volatile struct S vs; struct S g(void); struct S *ps;
typedef __typeof__(cs.a) T1;
typedef __typeof__(vs.a) T2;
typedef __typeof__(s.c) T3;
typedef __typeof__(g().a) T4;
typedef __typeof__(g().arr) T5;
typedef __typeof__(s.x) T6;
typedef __typeof__(s.z) T7;
typedef __typeof__(ps->arr) T8;
typedef __typeof__(cs.arr) T9;
typedef __typeof__(g().arr + 0) T10;
typedef __typeof__(&cs.arr[1]) T11;
```
```
(no diagnostics)
```
-pedantic: same.
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 referenced a 'int'
  FieldDecl col:29 referenced c 'const int'
  FieldDecl col:36 referenced arr 'int[3]'
  RecordDecl col:44 struct definition
  FieldDecl col:44 implicit referenced 'struct S::(anonymous at t.c:1:44)'
  IndirectFieldDecl col:57 implicit x 'int'
  RecordDecl col:63 union definition
  FieldDecl col:63 implicit referenced 'union S::(anonymous at t.c:1:63)'
  IndirectFieldDecl col:75 implicit y 'int'
  IndirectFieldDecl col:84 implicit z 'float'
VarDecl col:92 referenced s 'struct S'
VarDecl col:110 referenced cs 'const struct S'
VarDecl col:132 referenced vs 'volatile struct S'
FunctionDecl col:145 referenced g 'struct S (void)'
VarDecl col:164 referenced ps 'struct S *'
TypedefDecl col:26 T1 'typeof (cs.a)':'const int'
TypedefDecl col:26 T2 'typeof (vs.a)':'volatile int'
TypedefDecl col:25 T3 'typeof (s.c)':'const int'
TypedefDecl col:27 T4 'typeof (g().a)':'int'
TypedefDecl col:29 T5 'typeof (g().arr)':'int[3]'
TypedefDecl col:25 T6 'typeof (s.x)':'int'
TypedefDecl col:25 T7 'typeof (s.z)':'float'
TypedefDecl col:29 T8 'typeof (ps->arr)':'int[3]'
TypedefDecl col:28 T9 'typeof (cs.arr)':'const int[3]'
TypedefDecl col:33 T10 'typeof (g().arr + 0)':'int *'
TypedefDecl col:32 T11 'typeof (&cs.arr[1])':'const int *'
```

### 4. Subscripts and calls

#### 4.01 subscripts: both orders, non-pointers, non-integer index, void *, function pointer, incomplete
```c
int a[4]; int *p; int i; struct S { int m; } s; void *v; void (*fp)(void); struct I *ip; double d; char c;
typedef __typeof__(a[1]) T1;
typedef __typeof__(1[a]) T2;
typedef __typeof__(p[i]) T3;
int s1 = sizeof(i[1]);
int s2 = sizeof(a[p]);
int s3 = sizeof(a[1.0]);
int s4 = sizeof(p[p]);
int s5 = sizeof(s[0]);
int s6 = sizeof(v[0]);
int s7 = sizeof(fp[0]);
int s8 = sizeof(ip[0]);
int s9 = sizeof(a[c]);
int s10 = sizeof(d[a]);
int s11 = sizeof(a[s]);
int s12 = sizeof("abc"[1]);
int s13 = sizeof(1["abc"]);
```
```
t.c:5:18: error: subscripted value is not an array, pointer, or vector  <err_typecheck_subscript_value:Error>
t.c:6:18: error: array subscript is not an integer  <err_typecheck_subscript_not_integer:Error>
t.c:7:18: error: array subscript is not an integer  <err_typecheck_subscript_not_integer:Error>
t.c:8:18: error: array subscript is not an integer  <err_typecheck_subscript_not_integer:Error>
t.c:9:18: error: subscripted value is not an array, pointer, or vector  <err_typecheck_subscript_value:Error>
t.c:11:17: error: subscript of pointer to function type 'void (void)'  <err_subscript_function_type:Error>
t.c:12:19: error: subscript of pointer to incomplete type 'struct I'  <err_subscript_incomplete_or_sizeless_type:Error>
t.c:1:83: note: forward declaration of 'struct I'  <note_forward_declaration:Note>
t.c:14:19: error: array subscript is not an integer  <err_typecheck_subscript_not_integer:Error>
t.c:15:19: error: array subscript is not an integer  <err_typecheck_subscript_not_integer:Error>
```
-pedantic adds:
```
t.c:10:18: warning: subscript of a pointer to void is a GNU extension [-Wgnu-pointer-arith]  <ext_gnu_subscript_void_type:Extension>
t.c:10:16: warning: invalid application of 'sizeof' to a void type [-Wpointer-arith]  <ext_sizeof_alignof_void_type:Extension>
```
-pedantic-errors makes errors of: `10:18 subscript of a pointer to void is a GNU extension [-Wgnu-pointer-arith]`; `10:16 invalid application of 'sizeof' to a void type [-Wpointer-arith]`
AST:
```
VarDecl col:5 referenced a 'int[4]'
VarDecl col:16 referenced p 'int *'
VarDecl col:23 referenced i 'int'
RecordDecl col:33 struct S definition
  FieldDecl col:41 m 'int'
VarDecl col:46 referenced s 'struct S'
VarDecl col:55 referenced v 'void *'
VarDecl col:65 referenced fp 'void (*)(void)'
RecordDecl col:83 struct I
VarDecl col:86 referenced ip 'struct I *'
VarDecl col:97 referenced d 'double'
VarDecl col:105 referenced c 'char'
TypedefDecl col:26 T1 'typeof (a[1])':'int'
TypedefDecl col:26 T2 'typeof (1[a])':'int'
TypedefDecl col:26 T3 'typeof (p[i])':'int'
VarDecl col:5 s1 'int'
VarDecl col:5 s2 'int'
VarDecl col:5 s3 'int'
VarDecl col:5 s4 'int'
VarDecl col:5 s5 'int'
VarDecl col:5 s6 'int' cinit
VarDecl col:5 s7 'int'
VarDecl col:5 s8 'int'
VarDecl col:5 s9 'int' cinit
VarDecl col:5 s10 'int'
VarDecl col:5 s11 'int'
VarDecl col:5 s12 'int' cinit
VarDecl col:5 s13 'int' cinit
```

#### 4.02 constant out-of-bounds indexes (-Warray-bounds): in sizeof, in address constants, in initializers
```c
int a[4]; int m[2][3]; struct T { int f[2]; int g; } t;
int b1 = sizeof(a[5]);
int b2 = sizeof(a[-1]);
int *b3 = &a[4];
int *b4 = &a[5];
int *b5 = &a[-1];
int *b6 = a + 5;
int *b7 = &m[1][3];
int *b8 = &m[2][0];
int *b9 = &t.f[2];
int *b10 = &t.f[3];
int b11 = a[5];
int *b12 = &4[a];
int *b13 = &a[1000000000000];
char *b14 = &"abc"[5];
```
```
t.c:5:12: warning: array index 5 is past the end of the array (that has type 'int[4]') [-Warray-bounds]  <warn_array_index_exceeds_bounds:Warning>
t.c:1:1: note: array 'a' declared here  <note_array_declared_here:Note>
t.c:6:12: warning: array index -1 is before the beginning of the array [-Warray-bounds]  <warn_array_index_precedes_bounds:Warning>
t.c:1:1: note: array 'a' declared here  <note_array_declared_here:Note>
t.c:11:13: warning: array index 3 is past the end of the array (that has type 'int[2]') [-Warray-bounds]  <warn_array_index_exceeds_bounds:Warning>
t.c:1:35: note: array 'f' declared here  <note_array_declared_here:Note>
t.c:12:11: warning: array index 5 is past the end of the array (that has type 'int[4]') [-Warray-bounds]  <warn_array_index_exceeds_bounds:Warning>
t.c:1:1: note: array 'a' declared here  <note_array_declared_here:Note>
t.c:12:11: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:14:13: warning: array index 1000000000000 is past the end of the array (that has type 'int[4]') [-Warray-bounds]  <warn_array_index_exceeds_bounds:Warning>
t.c:1:1: note: array 'a' declared here  <note_array_declared_here:Note>
t.c:15:14: warning: array index 5 is past the end of the array (that has type 'char[4]') [-Warray-bounds]  <warn_array_index_exceeds_bounds:Warning>
```
-pedantic: same.

#### 4.03 -Warray-bounds-pointer-arithmetic and -Wchar-subscripts (not on by default)
```c
int a[4]; char c;
int *b6 = a + 5;
int *b7 = a - 1;
int s9 = sizeof(a[c]);
```
```
(no diagnostics)
```
-pedantic: same.
`-Warray-bounds-pointer-arithmetic -Wchar-subscripts`:
```
t.c:2:11: warning: the pointer incremented by 5 refers past the end of the array (that has type 'int[4]') [-Warray-bounds-pointer-arithmetic]  <warn_ptr_arith_exceeds_bounds:Warning+DefaultIgnore>
t.c:1:1: note: array 'a' declared here  <note_array_declared_here:Note>
t.c:3:11: warning: the pointer decremented by 1 refers before the beginning of the array [-Warray-bounds-pointer-arithmetic]  <warn_ptr_arith_precedes_bounds:Warning+DefaultIgnore>
t.c:1:1: note: array 'a' declared here  <note_array_declared_here:Note>
t.c:4:18: warning: array subscript is of type 'char' [-Wchar-subscripts]  <warn_subscript_is_char:Warning+DefaultIgnore>
```

#### 4.04 calls: argument count, non-functions
```c
int f0(void); int f1(int x); int f1u(int); int f2(int, int); int fv(int, ...); int fk(); int i; int *ip; int (*fp)(int); void fvoid(void);
int c1 = sizeof(f0(1));
int c2 = sizeof(f1());
int c3 = sizeof(f1u());
int c4 = sizeof(f2(1));
int c5 = sizeof(f2(1, 2, 3));
int c6 = sizeof(fv());
int c7 = sizeof(fk(1, 2));
int c8 = sizeof(i());
int c9 = sizeof(ip(1));
int c10 = sizeof(fp(1));
int c11 = sizeof((*fp)(1));
int c12 = sizeof((**fp)(1));
int c13 = sizeof(fp());
int c14 = sizeof(fvoid());
int c15 = sizeof(f0(fvoid()));
int c16 = sizeof(fv(1, fvoid()));
```
```
t.c:2:20: error: too many arguments to function call, expected 0, have 1  <err_typecheck_call_too_many_args:Error>
t.c:1:5: note: 'f0' declared here  <note_previous_decl:Note>
t.c:3:20: error: too few arguments to function call, single argument 'x' was not specified  <err_typecheck_call_too_few_args_one:Error>
t.c:1:19: note: 'f1' declared here  <note_previous_decl:Note>
t.c:4:21: error: too few arguments to function call, expected 1, have 0  <err_typecheck_call_too_few_args:Error>
t.c:1:34: note: 'f1u' declared here  <note_previous_decl:Note>
t.c:5:21: error: too few arguments to function call, expected 2, have 1  <err_typecheck_call_too_few_args:Error>
t.c:1:48: note: 'f2' declared here  <note_previous_decl:Note>
t.c:6:26: error: too many arguments to function call, expected 2, have 3  <err_typecheck_call_too_many_args:Error>
t.c:1:48: note: 'f2' declared here  <note_previous_decl:Note>
t.c:7:20: error: too few arguments to function call, expected at least 1, have 0  <err_typecheck_call_too_few_args_at_least:Error>
t.c:1:66: note: 'fv' declared here  <note_previous_decl:Note>
t.c:8:19: warning: passing arguments to 'fk' without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]  <warn_strict_uses_without_prototype:Warning>
t.c:9:18: error: called object type 'int' is not a function or function pointer  <err_typecheck_call_not_function:Error>
t.c:10:19: error: called object type 'int *' is not a function or function pointer  <err_typecheck_call_not_function:Error>
t.c:14:21: error: too few arguments to function call, expected 1, have 0  <err_typecheck_call_too_few_args:Error>
t.c:16:21: error: too many arguments to function call, expected 0, have 1  <err_typecheck_call_too_many_args:Error>
t.c:1:5: note: 'f0' declared here  <note_previous_decl:Note>
t.c:17:24: error: argument type 'void' is incomplete  <err_call_incomplete_argument:Error>
```
-pedantic adds:
```
t.c:1:86: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{1:87-1:87}:"void"
t.c:15:17: warning: invalid application of 'sizeof' to a void type [-Wpointer-arith]  <ext_sizeof_alignof_void_type:Extension>
```
-pedantic-errors makes errors of: `1:86 a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`; `15:17 invalid application of 'sizeof' to a void type [-Wpointer-arith]`

#### 4.05 calls: argument conversions
```c
int f1(int x); int fp1(int *p); int fcp(const int *p); int fd(double d); int fs(struct S { int m; } s); int fvp(void *p); int ffn(int (*g)(void)); int g0(void); int fc(char c); int fb(_Bool b);
int *ip; long *lp; const int *cip; struct S2 { int m; } s2; double d; int i; void *vp;
int a1 = sizeof(f1(ip));
int a2 = sizeof(fp1(i));
int a3 = sizeof(fp1(0));
int a4 = sizeof(fp1(1));
int a5 = sizeof(fp1(lp));
int a6 = sizeof(fp1(cip));
int a7 = sizeof(fcp(ip));
int a8 = sizeof(f1(s2));
int a9 = sizeof(fd(ip));
int a10 = sizeof(fvp(cip));
int a11 = sizeof(fp1(vp));
int a12 = sizeof(ffn(f1));
int a13 = sizeof(f1(1.5));
int a14 = sizeof(fc(300));
int a15 = sizeof(fb(ip));
int a16 = sizeof(fp1(d));
int a17 = sizeof(f1(d));
```
```
t.c:1:88: warning: declaration of 'struct S' will not be visible outside of this function [-Wvisibility]  <warn_decl_in_param_list:Warning>
t.c:3:20: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'int'; dereference with * [-Wint-conversion]  <ext_typecheck_convert_pointer_int:ExtWarn+DefaultError>
      fix-it:{3:20-3:20}:"*"
t.c:1:12: note: passing argument to parameter 'x' here  <note_parameter_named_here:Note>
t.c:4:21: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *'; take the address with & [-Wint-conversion]  <ext_typecheck_convert_int_pointer:ExtWarn+DefaultError>
      fix-it:{4:21-4:21}:"&"
t.c:1:29: note: passing argument to parameter 'p' here  <note_parameter_named_here:Note>
t.c:6:21: error: incompatible integer to pointer conversion passing 'int' to parameter of type 'int *' [-Wint-conversion]  <ext_typecheck_convert_int_pointer:ExtWarn+DefaultError>
t.c:1:29: note: passing argument to parameter 'p' here  <note_parameter_named_here:Note>
t.c:7:21: warning: incompatible pointer types passing 'long *' to parameter of type 'int *' [-Wincompatible-pointer-types]  <ext_typecheck_convert_incompatible_pointer:ExtWarn>
t.c:1:29: note: passing argument to parameter 'p' here  <note_parameter_named_here:Note>
t.c:8:21: warning: passing 'const int *' to parameter of type 'int *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]  <ext_typecheck_convert_discards_qualifiers:ExtWarn>
t.c:1:29: note: passing argument to parameter 'p' here  <note_parameter_named_here:Note>
t.c:10:20: error: passing 'struct S2' to parameter of incompatible type 'int'  <err_typecheck_convert_incompatible:Error>
t.c:1:12: note: passing argument to parameter 'x' here  <note_parameter_named_here:Note>
t.c:11:20: error: passing 'int *' to parameter of incompatible type 'double'  <err_typecheck_convert_incompatible:Error>
t.c:1:70: note: passing argument to parameter 'd' here  <note_parameter_named_here:Note>
t.c:12:22: warning: passing 'const int *' to parameter of type 'void *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]  <ext_typecheck_convert_discards_qualifiers:ExtWarn>
t.c:1:119: note: passing argument to parameter 'p' here  <note_parameter_named_here:Note>
t.c:14:22: error: incompatible function pointer types passing 'int (int)' to parameter of type 'int (*)(void)' [-Wincompatible-function-pointer-types]  <ext_typecheck_convert_incompatible_function_pointer:ExtWarn+DefaultError>
t.c:1:137: note: passing argument to parameter 'g' here  <note_parameter_named_here:Note>
t.c:18:22: error: passing 'double' to parameter of incompatible type 'int *'  <err_typecheck_convert_incompatible:Error>
t.c:1:29: note: passing argument to parameter 'p' here  <note_parameter_named_here:Note>
```
-pedantic: same.
-pedantic-errors makes errors of: `7:21 incompatible pointer types passing 'long *' to parameter of type 'int *' [-Wincompatible-pointer-types]`; `8:21 passing 'const int *' to parameter of type 'int *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]`; `12:22 passing 'const int *' to parameter of type 'void *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]`

#### 4.06 calls to unprototyped functions and variadic default promotions
```c
int fk(); int fk2(a, b) int a, b; { return 0; } int fv(int, ...); float fl; char c; struct S { int m; } s;
int k1 = sizeof(fk(1));
int k2 = sizeof(fk2(1));
int k3 = sizeof(fk2(1, 2, 3));
int k4 = sizeof(fv(1, fl, c, s));
int k5 = sizeof(fk(fl));
```
```
t.c:1:15: warning: a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]  <warn_non_prototype_changes_behavior:Warning>
t.c:2:19: warning: passing arguments to 'fk' without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]  <warn_strict_uses_without_prototype:Warning>
t.c:3:22: warning: too few arguments in call to 'fk2'  <warn_call_wrong_number_of_arguments:Warning>
t.c:4:28: warning: too many arguments in call to 'fk2'  <warn_call_wrong_number_of_arguments:Warning>
t.c:6:19: warning: passing arguments to 'fk' without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]  <warn_strict_uses_without_prototype:Warning>
```
-pedantic adds:
```
t.c:1:7: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{1:8-1:8}:"void"
```
-pedantic-errors makes errors of: `1:7 a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`
AST:
```
FunctionDecl col:5 referenced fk 'int ()'
FunctionDecl col:15 referenced fk2 'int (int, int)'
  ParmVarDecl col:29 a 'int'
  ParmVarDecl col:32 b 'int'
  CompoundStmt
    ReturnStmt
      IntegerLiteral 'int' 0
FunctionDecl col:53 referenced fv 'int (int, ...)'
  ParmVarDecl col:59 'int'
VarDecl col:73 referenced fl 'float'
VarDecl col:82 referenced c 'char'
RecordDecl col:92 struct S definition
  FieldDecl col:100 m 'int'
VarDecl col:105 referenced s 'struct S'
VarDecl col:5 k1 'int' cinit
  ImplicitCastExpr 'int' <IntegralCast>
    UnaryExprOrTypeTraitExpr 'unsigned long' sizeof
      ParenExpr 'int'
        CallExpr 'int'
          ImplicitCastExpr 'int (*)()' <FunctionToPointerDecay>
            DeclRefExpr 'int ()' Function 'fk' 'int ()' non_odr_use_unevaluated
          IntegerLiteral 'int' 1
VarDecl col:5 k2 'int' cinit
  ImplicitCastExpr 'int' <IntegralCast>
    UnaryExprOrTypeTraitExpr 'unsigned long' sizeof
      ParenExpr 'int'
        CallExpr 'int'
          ImplicitCastExpr 'int (*)()' <FunctionToPointerDecay>
            DeclRefExpr 'int ()' Function 'fk2' 'int (int, int)' non_odr_use_unevaluated
          IntegerLiteral 'int' 1
VarDecl col:5 k3 'int' cinit
  ImplicitCastExpr 'int' <IntegralCast>
    UnaryExprOrTypeTraitExpr 'unsigned long' sizeof
      ParenExpr 'int'
        CallExpr 'int'
          ImplicitCastExpr 'int (*)()' <FunctionToPointerDecay>
            DeclRefExpr 'int ()' Function 'fk2' 'int (int, int)' non_odr_use_unevaluated
          IntegerLiteral 'int' 1
          IntegerLiteral 'int' 2
          IntegerLiteral 'int' 3
VarDecl col:5 k4 'int' cinit
  ImplicitCastExpr 'int' <IntegralCast>
    UnaryExprOrTypeTraitExpr 'unsigned long' sizeof
      ParenExpr 'int'
        CallExpr 'int'
          ImplicitCastExpr 'int (*)(int, ...)' <FunctionToPointerDecay>
            DeclRefExpr 'int (int, ...)' Function 'fv' 'int (int, ...)' non_odr_use_unevaluated
          IntegerLiteral 'int' 1
          ImplicitCastExpr 'double' <FloatingCast>
            ImplicitCastExpr 'float' <LValueToRValue>
              DeclRefExpr 'float' lvalue Var 'fl' 'float' non_odr_use_unevaluated
          ImplicitCastExpr 'int' <IntegralCast>
            ImplicitCastExpr 'char' <LValueToRValue>
              DeclRefExpr 'char' lvalue Var 'c' 'char' non_odr_use_unevaluated
          ImplicitCastExpr 'struct S' <LValueToRValue>
            DeclRefExpr 'struct S' lvalue Var 's' 'struct S' non_odr_use_unevaluated
VarDecl col:5 k5 'int' cinit
  ImplicitCastExpr 'int' <IntegralCast>
    UnaryExprOrTypeTraitExpr 'unsigned long' sizeof
      ParenExpr 'int'
        CallExpr 'int'
          ImplicitCastExpr 'int (*)()' <FunctionToPointerDecay>
            DeclRefExpr 'int ()' Function 'fk' 'int ()' non_odr_use_unevaluated
          ImplicitCastExpr 'double' <FloatingCast>
            ImplicitCastExpr 'float' <LValueToRValue>
              DeclRefExpr 'float' lvalue Var 'fl' 'float' non_odr_use_unevaluated
```

#### 4.07 calls to undeclared functions at file scope, implicitly declared library builtins
```c
int u1 = sizeof(undeclared(1));
int u2 = sizeof(abs(1));
int u3 = sizeof(strlen("x"));
int u4 = sizeof(__builtin_strlen("x"));
int u5 = sizeof(__builtin_abs(1));
int u6 = sizeof(__builtin_nonexistent(1));
```
```
t.c:1:17: error: call to undeclared function 'undeclared'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]  <ext_implicit_function_decl_c99:ExtWarn+DefaultError>
t.c:2:17: error: call to undeclared library function 'abs' with type 'int (int)'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]  <ext_implicit_lib_function_decl_c99:ExtWarn+DefaultError>
t.c:2:17: note: include the header <stdlib.h> or explicitly provide a declaration for 'abs'  <note_include_header_or_declare:Note>
t.c:3:17: error: call to undeclared library function 'strlen' with type 'unsigned long (const char *)'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]  <ext_implicit_lib_function_decl_c99:ExtWarn+DefaultError>
t.c:3:17: note: include the header <string.h> or explicitly provide a declaration for 'strlen'  <note_include_header_or_declare:Note>
t.c:6:17: error: use of unknown builtin '__builtin_nonexistent' [-Wimplicit-function-declaration]  <warn_builtin_unknown:Warning+DefaultError>
```
-pedantic: same.

#### 4.08 calls in constant contexts: array size, enumerator, static initializer, _Static_assert
```c
int f0(void); struct R { int m; } r(void);
int a1[f0()];
enum { E = f0() };
int a3 = f0();
_Static_assert(f0(), "x");
int a4[sizeof(f0())];
int a5 = sizeof(r().m);
typedef __typeof__(f0()) T1;
```
```
t.c:2:5: error: variable length array declaration not allowed at file scope  <err_vla_decl_in_file_scope:Error>
t.c:3:12: error: expression is not an integer constant expression  <err_expr_not_ice:Error>
t.c:4:10: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:5:16: error: static assertion expression is not an integral constant expression  <err_static_assert_expression_is_not_constant:Error>
```
-pedantic: same.
AST:
```
FunctionDecl col:5 used f0 'int (void)'
RecordDecl col:22 struct R definition
  FieldDecl col:30 referenced m 'int'
FunctionDecl col:35 referenced r 'struct R (void)'
VarDecl col:5 invalid a1 'int[f0()]'
EnumDecl col:1
  EnumConstantDecl col:8 E 'int'
VarDecl col:5 a3 'int' cinit
StaticAssertDecl col:1
VarDecl col:5 a4 'int[4]'
VarDecl col:5 a5 'int' cinit
TypedefDecl col:26 T1 'typeof (f0())':'int'
```

### 5. Assignment, compound assignment, increment and decrement, comma

#### 5.01 assignment to non-lvalues, const objects, arrays, functions
```c
int i; const int ci; int a[2]; int f(void); struct S { int m; const int cm; } s; const int *cp; struct S g(void); struct S2 { int m; } const cs2;
int x1 = sizeof(1 = i);
int x2 = sizeof(ci = 1);
int x3 = sizeof(a = a);
int x4 = sizeof(f = f);
int x5 = sizeof((i, i) = 1);
int x6 = sizeof((int)i = 1);
int x7 = sizeof(s.cm = 1);
int x8 = sizeof(s = s);
int x9 = sizeof(*cp = 1);
int x10 = sizeof(g().m = 1);
int x11 = sizeof(cs2.m = 1);
int x12 = sizeof(cs2 = cs2);
int x13 = sizeof((i) = 1);
int x14 = sizeof("ab"[0] = 1);
int x15 = sizeof(i + 1 = 1);
```
```
t.c:2:19: error: expression is not assignable  <err_typecheck_expression_not_modifiable_lvalue:Error>
t.c:3:20: error: cannot assign to variable 'ci' with const-qualified type 'const int'  <err_typecheck_assign_const:Error>
t.c:1:18: note: variable 'ci' declared const here  <note_typecheck_assign_const:Note>
t.c:4:19: error: array type 'int[2]' is not assignable  <err_typecheck_array_not_modifiable_lvalue:Error>
t.c:5:19: error: non-object type 'int (void)' is not assignable  <err_typecheck_non_object_not_modifiable_lvalue:Error>
t.c:6:24: error: expression is not assignable  <err_typecheck_expression_not_modifiable_lvalue:Error>
t.c:7:17: error: assignment to cast is illegal, lvalue casts are not supported  <err_typecheck_lvalue_casts_not_supported:Error>
t.c:8:22: error: cannot assign to non-static data member 'cm' with const-qualified type 'const int'  <err_typecheck_assign_const:Error>
t.c:1:73: note: non-static data member 'cm' declared const here  <note_typecheck_assign_const:Note>
t.c:9:19: error: cannot assign to variable 's' with const-qualified data member 'cm'  <err_typecheck_assign_const:Error>
t.c:1:73: note: data member 'cm' declared const here  <note_typecheck_assign_const:Note>
t.c:10:21: error: read-only variable is not assignable  <err_typecheck_assign_const:Error>
t.c:11:24: error: expression is not assignable  <err_typecheck_expression_not_modifiable_lvalue:Error>
t.c:12:24: error: cannot assign to variable 'cs2' with const-qualified type 'const struct S2'  <err_typecheck_assign_const:Error>
t.c:1:142: note: variable 'cs2' declared const here  <note_typecheck_assign_const:Note>
t.c:13:22: error: cannot assign to variable 'cs2' with const-qualified type 'const struct S2'  <err_typecheck_assign_const:Error>
t.c:1:142: note: variable 'cs2' declared const here  <note_typecheck_assign_const:Note>
t.c:14:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:15:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:16:24: error: expression is not assignable  <err_typecheck_expression_not_modifiable_lvalue:Error>
```
-pedantic: same.

#### 5.02 simple assignment: type constraints
```c
int i; int *p; const int *cp; long *lp; void *v; struct S { int m; } s; float fl; char c; _Bool b; void (*fp)(void); void (*gp)(int); unsigned *up; char *cs; signed char *scs; unsigned char *ucs;
int y1 = sizeof(i = p);
int y2 = sizeof(p = i);
int y3 = sizeof(p = 0);
int y4 = sizeof(p = lp);
int y5 = sizeof(p = cp);
int y6 = sizeof(p = v);
int y7 = sizeof(v = cp);
int y8 = sizeof(s = 1);
int y9 = sizeof(i = s);
int y10 = sizeof(i = fl);
int y11 = sizeof(b = p);
int y12 = sizeof(fp = gp);
int y13 = sizeof(fp = v);
int y14 = sizeof(v = fp);
int y15 = sizeof(p = up);
int y16 = sizeof(cs = ucs);
int y17 = sizeof(cs = scs);
int y18 = sizeof(fp = 0);
int y19 = sizeof(fp = 1);
int y20 = sizeof(p = 1.0);
int y21 = sizeof(fl = p);
```
```
t.c:2:19: error: incompatible pointer to integer conversion assigning to 'int' from 'int *'; dereference with * [-Wint-conversion]  <ext_typecheck_convert_pointer_int:ExtWarn+DefaultError>
      fix-it:{2:21-2:21}:"*"
t.c:2:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:3:19: error: incompatible integer to pointer conversion assigning to 'int *' from 'int'; take the address with & [-Wint-conversion]  <ext_typecheck_convert_int_pointer:ExtWarn+DefaultError>
      fix-it:{3:21-3:21}:"&"
t.c:3:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:4:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:5:19: warning: incompatible pointer types assigning to 'int *' from 'long *' [-Wincompatible-pointer-types]  <ext_typecheck_convert_incompatible_pointer:ExtWarn>
t.c:5:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:6:19: warning: assigning to 'int *' from 'const int *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]  <ext_typecheck_convert_discards_qualifiers:ExtWarn>
t.c:6:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:7:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:8:19: warning: assigning to 'void *' from 'const int *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]  <ext_typecheck_convert_discards_qualifiers:ExtWarn>
t.c:8:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:9:19: error: assigning to 'struct S' from incompatible type 'int'  <err_typecheck_convert_incompatible:Error>
t.c:10:19: error: assigning to 'int' from incompatible type 'struct S'  <err_typecheck_convert_incompatible:Error>
t.c:11:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:12:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:13:21: error: incompatible function pointer types assigning to 'void (*)(void)' from 'void (*)(int)' [-Wincompatible-function-pointer-types]  <ext_typecheck_convert_incompatible_function_pointer:ExtWarn+DefaultError>
t.c:13:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:14:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:15:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:16:20: warning: assigning to 'int *' from 'unsigned int *' converts between pointers to integer types with different sign [-Wpointer-sign]  <ext_typecheck_convert_incompatible_pointer_sign:ExtWarn>
t.c:16:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:17:21: warning: assigning to 'char *' from 'unsigned char *' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not [-Wpointer-sign]  <ext_typecheck_convert_incompatible_pointer_sign:ExtWarn>
t.c:17:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:18:21: warning: assigning to 'char *' from 'signed char *' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not [-Wpointer-sign]  <ext_typecheck_convert_incompatible_pointer_sign:ExtWarn>
t.c:18:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:19:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:20:21: error: incompatible integer to pointer conversion assigning to 'void (*)(void)' from 'int' [-Wint-conversion]  <ext_typecheck_convert_int_pointer:ExtWarn+DefaultError>
t.c:20:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:21:20: error: assigning to 'int *' from incompatible type 'double'  <err_typecheck_convert_incompatible:Error>
t.c:22:21: error: assigning to 'float' from incompatible type 'int *'  <err_typecheck_convert_incompatible:Error>
```
-pedantic adds:
```
t.c:14:21: warning: assigning to 'void (*)(void)' from 'void *' converts between void pointer and function pointer [-Wpedantic]  <ext_typecheck_convert_pointer_void_func:Extension>
t.c:15:20: warning: assigning to 'void *' from 'void (*)(void)' converts between void pointer and function pointer [-Wpedantic]  <ext_typecheck_convert_pointer_void_func:Extension>
```
-pedantic-errors makes errors of: `5:19 incompatible pointer types assigning to 'int *' from 'long *' [-Wincompatible-pointer-types]`; `6:19 assigning to 'int *' from 'const int *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]`; `8:19 assigning to 'void *' from 'const int *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]`; `14:21 assigning to 'void (*)(void)' from 'void *' converts between void pointer and function pointer [-Wpedantic]`; `15:20 assigning to 'void *' from 'void (*)(void)' converts between void pointer and function pointer [-Wpedantic]`; `16:20 assigning to 'int *' from 'unsigned int *' converts between pointers to integer types with different sign [-Wpointer-sign]`; `17:21 assigning to 'char *' from 'unsigned char *' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not [-Wpointer-sign]`; `18:21 assigning to 'char *' from 'signed char *' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not [-Wpointer-sign]`

#### 5.03 assignment: nested pointer qualifiers, pointers to arrays
```c
int **pp; const int **cpp; int *const *pcp; int (*pa)[3]; int (*pb)[4]; int (*pu)[]; const int (*cpa)[3]; void **vpp;
int z1 = sizeof(cpp = pp);
int z2 = sizeof(pcp = pp);
int z3 = sizeof(pa = pb);
int z4 = sizeof(pa = pu);
int z5 = sizeof(cpa = pa);
int z6 = sizeof(vpp = pp);
int z7 = sizeof(pp = cpp);
```
```
t.c:2:21: warning: assigning to 'const int **' from 'int **' discards qualifiers in nested pointer types [-Wincompatible-pointer-types-discards-qualifiers]  <ext_nested_pointer_qualifier_mismatch:ExtWarn>
t.c:2:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:3:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:4:20: warning: incompatible pointer types assigning to 'int (*)[3]' from 'int (*)[4]' [-Wincompatible-pointer-types]  <ext_typecheck_convert_incompatible_pointer:ExtWarn>
t.c:4:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:5:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:6:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:7:21: warning: incompatible pointer types assigning to 'void **' from 'int **' [-Wincompatible-pointer-types]  <ext_typecheck_convert_incompatible_pointer:ExtWarn>
t.c:7:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:8:20: warning: assigning to 'int **' from 'const int **' discards qualifiers in nested pointer types [-Wincompatible-pointer-types-discards-qualifiers]  <ext_nested_pointer_qualifier_mismatch:ExtWarn>
t.c:8:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
```
-pedantic: same.
-pedantic-errors makes errors of: `2:21 assigning to 'const int **' from 'int **' discards qualifiers in nested pointer types [-Wincompatible-pointer-types-discards-qualifiers]`; `4:20 incompatible pointer types assigning to 'int (*)[3]' from 'int (*)[4]' [-Wincompatible-pointer-types]`; `7:21 incompatible pointer types assigning to 'void **' from 'int **' [-Wincompatible-pointer-types]`; `8:20 assigning to 'int **' from 'const int **' discards qualifiers in nested pointer types [-Wincompatible-pointer-types-discards-qualifiers]`

#### 5.04 assignment: literal and constant conversions (in sizeof and in a static initializer)
```c
int i; char c; float fl; _Bool b; unsigned char uc; short sh;
int w1 = sizeof(i = 1.5);
int w2 = sizeof(c = 300);
int w3 = sizeof(fl = 16777217);
int w4 = sizeof(b = 2);
int w5 = sizeof(uc = -1);
int w6 = sizeof(sh = 70000);
int w7 = sizeof(i = 1e10);
int w8 = sizeof(c += 300);
```
```
t.c:2:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:3:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:4:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:5:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:6:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:7:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:8:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:9:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
```
-pedantic: same.

#### 5.05 compound assignment: operand constraints
```c
int i; int *p; float fl; struct S { int m; } s; void *v; const int ci; double d;
int c1 = sizeof(i += p);
int c2 = sizeof(p += 1);
int c3 = sizeof(p -= 1);
int c4 = sizeof(p *= 2);
int c5 = sizeof(p -= p);
int c6 = sizeof(fl %= 2);
int c7 = sizeof(i %= fl);
int c8 = sizeof(fl <<= 1);
int c9 = sizeof(s += 1);
int c10 = sizeof(v += 1);
int c11 = sizeof(ci += 1);
int c12 = sizeof(p += 1.0);
int c13 = sizeof(i += d);
int c14 = sizeof(p += p);
int c15 = sizeof(i |= 1.0);
typedef __typeof__(i += d) T1;
typedef __typeof__(p += 1) T2;
typedef __typeof__(i = d) T3;
```
```
t.c:2:19: error: incompatible pointer to integer conversion assigning to 'int' from 'int *'; dereference with * [-Wint-conversion]  <ext_typecheck_convert_pointer_int:ExtWarn+DefaultError>
      fix-it:{2:22-2:22}:"*"
t.c:2:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:3:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:4:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:5:19: error: invalid operands to binary expression ('int *' and 'int')  <err_typecheck_invalid_operands:Error>
t.c:6:19: error: incompatible integer to pointer conversion assigning to 'int *' from 'long' [-Wint-conversion]  <ext_typecheck_convert_int_pointer:ExtWarn+DefaultError>
t.c:6:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:7:20: error: invalid operands to binary expression ('float' and 'int')  <err_typecheck_invalid_operands:Error>
t.c:8:19: error: invalid operands to binary expression ('int' and 'float')  <err_typecheck_invalid_operands:Error>
t.c:9:20: error: invalid operands to binary expression ('float' and 'int')  <err_typecheck_invalid_operands:Error>
t.c:10:19: error: invalid operands to binary expression ('struct S' and 'int')  <err_typecheck_invalid_operands:Error>
t.c:11:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:12:21: error: cannot assign to variable 'ci' with const-qualified type 'const int'  <err_typecheck_assign_const:Error>
t.c:1:68: note: variable 'ci' declared const here  <note_typecheck_assign_const:Note>
t.c:13:20: error: invalid operands to binary expression ('int *' and 'double')  <err_typecheck_invalid_operands:Error>
t.c:14:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:15:20: error: invalid operands to binary expression ('int *' and 'int *')  <err_typecheck_invalid_operands:Error>
t.c:16:20: error: invalid operands to binary expression ('int' and 'double')  <err_typecheck_invalid_operands:Error>
```
-pedantic adds:
```
t.c:11:20: warning: arithmetic on a pointer to void is a GNU extension [-Wgnu-pointer-arith]  <ext_gnu_void_ptr:Extension>
```
-pedantic-errors makes errors of: `11:20 arithmetic on a pointer to void is a GNU extension [-Wgnu-pointer-arith]`
AST:
```
VarDecl col:5 referenced i 'int'
VarDecl col:13 referenced p 'int *'
VarDecl col:22 referenced fl 'float'
RecordDecl col:33 struct S definition
  FieldDecl col:41 m 'int'
VarDecl col:46 referenced s 'struct S'
VarDecl col:55 referenced v 'void *'
VarDecl col:68 referenced ci 'const int'
VarDecl col:79 referenced d 'double'
VarDecl col:5 c1 'int' cinit
VarDecl col:5 c2 'int' cinit
VarDecl col:5 c3 'int' cinit
VarDecl col:5 c4 'int' cinit
VarDecl col:5 c5 'int' cinit
VarDecl col:5 c6 'int' cinit
VarDecl col:5 c7 'int' cinit
VarDecl col:5 c8 'int' cinit
VarDecl col:5 c9 'int' cinit
VarDecl col:5 c10 'int' cinit
VarDecl col:5 c11 'int' cinit
VarDecl col:5 c12 'int' cinit
VarDecl col:5 c13 'int' cinit
VarDecl col:5 c14 'int' cinit
VarDecl col:5 c15 'int' cinit
TypedefDecl col:28 T1 'typeof (i += d)':'int'
TypedefDecl col:28 T2 'typeof (p += 1)':'int *'
TypedefDecl col:27 T3 'typeof (i = d)':'int'
```

#### 5.06 ++ and --: operand constraints and result types
```c
int i; const int ci; int *p; void *v; void (*fp)(void); struct S { int m; } s; float fl; int a[2]; _Bool b; struct I *ip; _Complex double cd; enum E { X } e; char c;
int d1 = sizeof(i++);
int d2 = sizeof(++ci);
int d3 = sizeof(1++);
int d4 = sizeof(p++);
int d5 = sizeof(v++);
int d6 = sizeof(fp++);
int d7 = sizeof(s++);
int d8 = sizeof(fl--);
int d9 = sizeof(a++);
int d10 = sizeof(b++);
int d11 = sizeof(ip++);
int d12 = sizeof(cd++);
int d13 = sizeof(e++);
int d14 = sizeof(--b);
int d15 = sizeof(i++++);
int d16 = sizeof(++i++);
typedef __typeof__(c++) T1;
typedef __typeof__(++c) T2;
typedef __typeof__(b++) T3;
typedef __typeof__(e--) T4;
```
```
t.c:2:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:3:17: error: cannot assign to variable 'ci' with const-qualified type 'const int'  <err_typecheck_assign_const:Error>
t.c:1:18: note: variable 'ci' declared const here  <note_typecheck_assign_const:Note>
t.c:4:18: error: expression is not assignable  <err_typecheck_expression_not_modifiable_lvalue:Error>
t.c:5:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:6:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:7:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:8:18: error: cannot increment value of type 'struct S'  <err_typecheck_illegal_increment_decrement:Error>
t.c:9:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:10:18: error: cannot increment value of type 'int[2]'  <err_typecheck_illegal_increment_decrement:Error>
t.c:11:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:12:20: error: arithmetic on a pointer to an incomplete type 'struct I'  <err_typecheck_arithmetic_incomplete_or_sizeless_type:Error>
t.c:1:116: note: forward declaration of 'struct I'  <note_forward_declaration:Note>
t.c:13:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:14:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:15:17: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:16:21: error: expression is not assignable  <err_typecheck_expression_not_modifiable_lvalue:Error>
t.c:17:18: error: expression is not assignable  <err_typecheck_expression_not_modifiable_lvalue:Error>
```
-pedantic adds:
```
t.c:6:18: warning: arithmetic on a pointer to void is a GNU extension [-Wgnu-pointer-arith]  <ext_gnu_void_ptr:Extension>
t.c:7:19: warning: arithmetic on a pointer to the function type 'void (void)' is a GNU extension [-Wgnu-pointer-arith]  <ext_gnu_ptr_func_arith:Extension>
t.c:13:20: warning: ISO C does not support '++'/'--' on complex integer type '_Complex double' [-Wpedantic]  <ext_integer_increment_complex:Extension>
```
-pedantic-errors makes errors of: `6:18 arithmetic on a pointer to void is a GNU extension [-Wgnu-pointer-arith]`; `7:19 arithmetic on a pointer to the function type 'void (void)' is a GNU extension [-Wgnu-pointer-arith]`; `13:20 ISO C does not support '++'/'--' on complex integer type '_Complex double' [-Wpedantic]`
AST:
```
VarDecl col:5 referenced i 'int'
VarDecl col:18 referenced ci 'const int'
VarDecl col:27 referenced p 'int *'
VarDecl col:36 referenced v 'void *'
VarDecl col:46 referenced fp 'void (*)(void)'
RecordDecl col:64 struct S definition
  FieldDecl col:72 m 'int'
VarDecl col:77 referenced s 'struct S'
VarDecl col:86 referenced fl 'float'
VarDecl col:94 referenced a 'int[2]'
VarDecl col:106 referenced b '_Bool'
RecordDecl col:116 struct I
VarDecl col:119 referenced ip 'struct I *'
VarDecl col:139 referenced cd '_Complex double'
EnumDecl col:148 E
  EnumConstantDecl col:152 X 'int'
VarDecl col:156 referenced e 'enum E'
VarDecl col:164 referenced c 'char'
VarDecl col:5 d1 'int' cinit
VarDecl col:5 d2 'int' cinit
VarDecl col:5 d3 'int' cinit
VarDecl col:5 d4 'int' cinit
VarDecl col:5 d5 'int' cinit
VarDecl col:5 d6 'int' cinit
VarDecl col:5 d7 'int' cinit
VarDecl col:5 d8 'int' cinit
VarDecl col:5 d9 'int' cinit
VarDecl col:5 d10 'int' cinit
VarDecl col:5 d11 'int' cinit
VarDecl col:5 d12 'int' cinit
VarDecl col:5 d13 'int' cinit
VarDecl col:5 d14 'int' cinit
VarDecl col:5 d15 'int' cinit
VarDecl col:5 d16 'int' cinit
TypedefDecl col:25 T1 'typeof (c++)':'char'
TypedefDecl col:25 T2 'typeof (++c)':'char'
TypedefDecl col:25 T3 'typeof (b++)':'_Bool'
TypedefDecl col:25 T4 'typeof (e--)':'enum E'
```

#### 5.07 comma operator: result type and value, at file scope
```c
int a[3]; struct S { int m; } s; int i;
typedef __typeof__((1, a)) T1;
typedef __typeof__((0, s)) T2;
typedef __typeof__((i, 1.0f)) T3;
int k1 = (1, 2);
enum { E = (1, 2) };
int k2[(1, 2)];
_Static_assert((1, 2), "x");
int k3 = sizeof((i, a));
int k4 = sizeof(((void)0, a));
int *k5 = (0, a);
```
```
t.c:5:11: warning: left operand of comma operator has no effect [-Wunused-value]  <warn_unused_comma_left_operand:Warning>
t.c:6:13: warning: left operand of comma operator has no effect [-Wunused-value]  <warn_unused_comma_left_operand:Warning>
t.c:7:9: warning: left operand of comma operator has no effect [-Wunused-value]  <warn_unused_comma_left_operand:Warning>
t.c:7:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]  <ext_vla_folded_to_constant:ExtWarn>
t.c:8:17: warning: left operand of comma operator has no effect [-Wunused-value]  <warn_unused_comma_left_operand:Warning>
t.c:9:19: warning: sizeof on pointer operation will return size of 'int *' instead of 'int[3]' [-Wsizeof-array-decay]  <warn_sizeof_array_decay:Warning>
t.c:10:25: warning: sizeof on pointer operation will return size of 'int *' instead of 'int[3]' [-Wsizeof-array-decay]  <warn_sizeof_array_decay:Warning>
t.c:11:12: warning: left operand of comma operator has no effect [-Wunused-value]  <warn_unused_comma_left_operand:Warning>
```
-pedantic adds:
```
t.c:6:12: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]  <ext_expr_not_ice:Extension>
t.c:8:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]  <ext_expr_not_ice:Extension>
```
-pedantic-errors makes errors of: `6:12 expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`; `7:5 variable length array folded to constant array as an extension [-Wgnu-folding-constant]`; `8:16 expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`
AST:
```
VarDecl col:5 used a 'int[3]'
RecordDecl col:18 struct S definition
  FieldDecl col:26 m 'int'
VarDecl col:31 referenced s 'struct S'
VarDecl col:38 referenced i 'int'
TypedefDecl col:28 T1 'typeof ((1 , a))':'int *'
TypedefDecl col:28 T2 'typeof ((0 , s))':'struct S'
TypedefDecl col:31 T3 'typeof ((i , 1.F))':'float'
VarDecl col:5 k1 'int' cinit
EnumDecl col:1
  EnumConstantDecl col:8 E 'int'
VarDecl col:5 k2 'int[2]'
StaticAssertDecl col:1
VarDecl col:5 k3 'int' cinit
VarDecl col:5 k4 'int' cinit
VarDecl col:6 k5 'int *' cinit
```

### 6. Casts

#### 6.01 casts to and from structures, unions, arrays, functions
```c
struct S { int m; } s; union U { int i; float f; } u; int i; double d; int *p; void (*fp)(void); int a[2];
int c1 = sizeof((struct S)s);
int c2 = sizeof((struct S)1);
int c3 = sizeof((int)s);
int c4 = sizeof((union U)i);
int c5 = sizeof((union U)d);
int c6 = sizeof((union U)u);
int c7 = sizeof((union U)1.5f);
int c8 = sizeof((int[2])p);
int c9 = sizeof((void(void))fp);
int c10 = sizeof((void)s);
int c11 = sizeof((float)p);
int c12 = sizeof((int *)d);
int c13 = sizeof((struct S *)i);
int c14 = sizeof((const struct S)s);
int c15 = sizeof((struct I)s);
int c16 = sizeof((void *)s);
int c17 = sizeof((union U)s);
typedef __typeof__((const int)i) T1;
typedef __typeof__((union U)i) T2;
typedef __typeof__((void)i) T3;
```
```
t.c:3:17: error: used type 'struct S' where arithmetic or pointer type is required  <err_typecheck_cond_expect_scalar:Error>
t.c:4:22: error: operand of type 'struct S' where arithmetic or pointer type is required  <err_typecheck_expect_scalar_operand:Error>
t.c:6:17: error: cast to union type from type 'double' not present in union  <err_typecheck_cast_to_union_no_type:Error>
t.c:9:17: error: used type 'int[2]' where arithmetic or pointer type is required  <err_typecheck_cond_expect_scalar:Error>
t.c:10:17: error: used type 'void (void)' where arithmetic or pointer type is required  <err_typecheck_cond_expect_scalar:Error>
t.c:12:25: error: pointer cannot be cast to type 'float'  <err_cast_pointer_to_non_pointer_int:Error>
t.c:13:25: error: operand of type 'double' cannot be cast to a pointer type  <err_cast_pointer_from_non_pointer_int:Error>
t.c:14:18: warning: cast to 'struct S *' from smaller integer type 'int' [-Wint-to-pointer-cast]  <warn_int_to_pointer_cast:Warning>
t.c:16:18: error: cast to incomplete type 'struct I'  <err_typecheck_cast_to_incomplete:Error>
t.c:16:26: note: forward declaration of 'struct I'  <note_forward_declaration:Note>
t.c:17:26: error: operand of type 'struct S' where arithmetic or pointer type is required  <err_typecheck_expect_scalar_operand:Error>
t.c:18:18: error: cast to union type from type 'struct S' not present in union  <err_typecheck_cast_to_union_no_type:Error>
```
-pedantic adds:
```
t.c:2:17: warning: C99 forbids casting nonscalar type 'struct S' to the same type [-Wpedantic]  <ext_typecheck_cast_nonscalar:Extension>
t.c:5:17: warning: cast to union type is a GNU extension [-Wgnu-union-cast]  <ext_typecheck_cast_to_union:Extension>
t.c:7:17: warning: C99 forbids casting nonscalar type 'union U' to the same type [-Wpedantic]  <ext_typecheck_cast_nonscalar:Extension>
t.c:8:17: warning: cast to union type is a GNU extension [-Wgnu-union-cast]  <ext_typecheck_cast_to_union:Extension>
t.c:11:17: warning: invalid application of 'sizeof' to a void type [-Wpointer-arith]  <ext_sizeof_alignof_void_type:Extension>
t.c:15:18: warning: C99 forbids casting nonscalar type 'const struct S' to the same type [-Wpedantic]  <ext_typecheck_cast_nonscalar:Extension>
t.c:20:20: warning: cast to union type is a GNU extension [-Wgnu-union-cast]  <ext_typecheck_cast_to_union:Extension>
```
-pedantic-errors makes errors of: `2:17 C99 forbids casting nonscalar type 'struct S' to the same type [-Wpedantic]`; `5:17 cast to union type is a GNU extension [-Wgnu-union-cast]`; `7:17 C99 forbids casting nonscalar type 'union U' to the same type [-Wpedantic]`; `8:17 cast to union type is a GNU extension [-Wgnu-union-cast]`; `11:17 invalid application of 'sizeof' to a void type [-Wpointer-arith]`; `15:18 C99 forbids casting nonscalar type 'const struct S' to the same type [-Wpedantic]`; `20:20 cast to union type is a GNU extension [-Wgnu-union-cast]`
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 m 'int'
VarDecl col:21 referenced s 'struct S'
RecordDecl col:30 union U definition
  FieldDecl col:38 i 'int'
  FieldDecl col:47 f 'float'
VarDecl col:52 referenced u 'union U'
VarDecl col:59 referenced i 'int'
VarDecl col:69 referenced d 'double'
VarDecl col:77 referenced p 'int *'
VarDecl col:87 referenced fp 'void (*)(void)'
VarDecl col:102 a 'int[2]'
VarDecl col:5 c1 'int' cinit
VarDecl col:5 c2 'int'
VarDecl col:5 c3 'int'
VarDecl col:5 c4 'int' cinit
VarDecl col:5 c5 'int'
VarDecl col:5 c6 'int' cinit
VarDecl col:5 c7 'int' cinit
VarDecl col:5 c8 'int'
VarDecl col:5 c9 'int'
VarDecl col:5 c10 'int' cinit
VarDecl col:5 c11 'int'
VarDecl col:5 c12 'int'
VarDecl col:5 c13 'int' cinit
VarDecl col:5 c14 'int' cinit
VarDecl col:5 c15 'int'
RecordDecl col:26 struct I
VarDecl col:5 c16 'int'
VarDecl col:5 c17 'int'
TypedefDecl col:34 T1 'typeof ((const int)i)':'int'
TypedefDecl col:32 T2 'typeof ((union U)i)':'union U'
TypedefDecl col:29 T3 'typeof ((void)i)':'void'
```

#### 6.02 pointer <-> integer casts of different sizes (in sizeof, unevaluated)
```c
int *p; char c; int i; long l; _Bool b; void (*fp)(void); enum E { X } e; unsigned long long ull; __int128 i128;
int k1 = sizeof((int)p);
int k2 = sizeof((char)p);
int k3 = sizeof((long)p);
int k4 = sizeof((_Bool)p);
int k5 = sizeof((int *)c);
int k6 = sizeof((int *)i);
int k7 = sizeof((int *)l);
int k8 = sizeof((int)fp);
int k9 = sizeof((void (*)(void))i);
int k10 = sizeof((enum E)p);
int k11 = sizeof((int *)e);
int k12 = sizeof((unsigned long long)p);
int k13 = sizeof((__int128)p);
int k14 = sizeof((int *)i128);
int k15 = sizeof((int *)b);
int k16 = sizeof((short)p);
```
```
t.c:2:17: warning: cast to smaller integer type 'int' from 'int *' [-Wpointer-to-int-cast]  <warn_pointer_to_int_cast:Warning>
t.c:3:17: warning: cast to smaller integer type 'char' from 'int *' [-Wpointer-to-int-cast]  <warn_pointer_to_int_cast:Warning>
t.c:6:17: warning: cast to 'int *' from smaller integer type 'char' [-Wint-to-pointer-cast]  <warn_int_to_pointer_cast:Warning>
t.c:7:17: warning: cast to 'int *' from smaller integer type 'int' [-Wint-to-pointer-cast]  <warn_int_to_pointer_cast:Warning>
t.c:9:17: warning: cast to smaller integer type 'int' from 'void (*)(void)' [-Wpointer-to-int-cast]  <warn_pointer_to_int_cast:Warning>
t.c:10:17: warning: cast to 'void (*)(void)' from smaller integer type 'int' [-Wint-to-pointer-cast]  <warn_int_to_pointer_cast:Warning>
t.c:11:18: warning: cast to smaller integer type 'enum E' from 'int *' [-Wpointer-to-enum-cast]  <warn_pointer_to_enum_cast:Warning>
t.c:17:18: warning: cast to smaller integer type 'short' from 'int *' [-Wpointer-to-int-cast]  <warn_pointer_to_int_cast:Warning>
```
-pedantic: same.
`--target=aarch64-linux-gnu`: same.
`--target=arm64-apple-macos`: same.
`--target=x86_64-apple-macos`: same.

#### 6.03 pointer <-> integer casts in static initializers (address constants)
```c
int g; void f(void);
long a1 = (long)&g;
int a2 = (int)&g;
char a3 = (char)&g;
_Bool a4 = (_Bool)&g;
unsigned long a5 = (unsigned long)f;
int a6 = (int)f;
int *a7 = (int *)1234;
int *a8 = (int *)(char)1;
int *a9 = (int *)(long)&g;
long a10 = (long)&g + 1;
long a11 = (long)&g * 2;
short a12 = (short)(long)&g;
long a13 = (long)(int)(long)&g;
__int128 a14 = (__int128)&g;
unsigned long long a15 = (unsigned long long)&g;
```
```
t.c:3:10: warning: cast to smaller integer type 'int' from 'int *' [-Wpointer-to-int-cast]  <warn_pointer_to_int_cast:Warning>
t.c:3:10: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:4:11: warning: cast to smaller integer type 'char' from 'int *' [-Wpointer-to-int-cast]  <warn_pointer_to_int_cast:Warning>
t.c:4:11: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:7:10: warning: cast to smaller integer type 'int' from 'void (*)(void)' [-Wpointer-to-int-cast]  <warn_pointer_to_int_cast:Warning>
t.c:7:10: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:12:21: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:13:13: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:14:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:15:16: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 used g 'int'
FunctionDecl col:13 used f 'void (void)'
VarDecl col:6 a1 'long' cinit
VarDecl col:5 a2 'int' cinit
VarDecl col:6 a3 'char' cinit
VarDecl col:7 a4 '_Bool' cinit
VarDecl col:15 a5 'unsigned long' cinit
VarDecl col:5 a6 'int' cinit
VarDecl col:6 a7 'int *' cinit
VarDecl col:6 a8 'int *' cinit
VarDecl col:6 a9 'int *' cinit
VarDecl col:6 a10 'long' cinit
VarDecl col:6 a11 'long' cinit
VarDecl col:7 a12 'short' cinit
VarDecl col:6 a13 'long' cinit
VarDecl col:10 a14 '__int128' cinit
VarDecl col:20 a15 'unsigned long long' cinit
```

#### 6.04 casts between object pointers, function pointers, void *, qualifiers
```c
int *p; const int *cp; void (*fp)(void); void *v; int (*fq)(int); double *dp;
typedef __typeof__((void *)fp) T1;
typedef __typeof__((void (*)(void))v) T2;
typedef __typeof__((int (*)(int))fp) T3;
typedef __typeof__((int *)cp) T4;
typedef __typeof__((double *)p) T5;
typedef __typeof__((int)1.5) T6;
void *v1 = (void *)fp;
```
```
t.c:8:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
```
-pedantic: same.
`-Wcast-qual -Wcast-align -Wbad-function-cast -Wcast-function-type`:
```
t.c:4:20: warning: cast from 'void (*)(void)' to 'int (*)(int)' converts to incompatible function type [-Wcast-function-type-strict]  <warn_cast_function_type_strict:Warning+DefaultIgnore>
t.c:5:27: warning: cast from 'const int *' to 'int *' drops const qualifier [-Wcast-qual]  <warn_cast_qual:Warning+DefaultIgnore>
t.c:6:20: warning: cast from 'int *' to 'double *' increases required alignment from 4 to 8 [-Wcast-align]  <warn_cast_align:Warning+DefaultIgnore>
t.c:8:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
```
AST:
```
VarDecl col:6 referenced p 'int *'
VarDecl col:20 referenced cp 'const int *'
VarDecl col:31 used fp 'void (*)(void)'
VarDecl col:48 referenced v 'void *'
VarDecl col:57 fq 'int (*)(int)'
VarDecl col:75 dp 'double *'
TypedefDecl col:32 T1 'typeof ((void *)fp)':'void *'
TypedefDecl col:39 T2 'typeof ((void (*)(void))v)':'void (*)(void)'
TypedefDecl col:38 T3 'typeof ((int (*)(int))fp)':'int (*)(int)'
TypedefDecl col:31 T4 'typeof ((int *)cp)':'int *'
TypedefDecl col:33 T5 'typeof ((double *)p)':'double *'
TypedefDecl col:30 T6 'typeof ((int)1.5)':'int'
VarDecl col:7 v1 'void *' cinit
```

#### 6.05 casts: implicit cast kinds in the AST
```c
int g; int *p; double d; float f; void (*fp)(void); _Bool b; struct S { int m; } s;
long k1 = (long)&g;
int *k2 = (int *)4;
double k3 = (double)3;
int k4 = (int)2.5;
float k5 = (float)2.5;
_Bool k6 = (_Bool)&g;
void *k7 = (void *)&g;
const int *k8 = (const int *)&g;
int k9 = sizeof((void)s);
```
```
(no diagnostics)
```
AST:
```
VarDecl col:5 used g 'int'
VarDecl col:13 p 'int *'
VarDecl col:23 d 'double'
VarDecl col:32 f 'float'
VarDecl col:42 fp 'void (*)(void)'
VarDecl col:59 b '_Bool'
RecordDecl col:69 struct S definition
  FieldDecl col:77 m 'int'
VarDecl col:82 referenced s 'struct S'
VarDecl col:6 k1 'long' cinit
  CStyleCastExpr 'long' <PointerToIntegral>
    UnaryOperator 'int *' prefix '&' cannot overflow
      DeclRefExpr 'int' lvalue Var 'g' 'int'
VarDecl col:6 k2 'int *' cinit
  CStyleCastExpr 'int *' <IntegralToPointer>
    IntegerLiteral 'int' 4
VarDecl col:8 k3 'double' cinit
  CStyleCastExpr 'double' <IntegralToFloating>
    IntegerLiteral 'int' 3
VarDecl col:5 k4 'int' cinit
  CStyleCastExpr 'int' <FloatingToIntegral>
    FloatingLiteral 'double' 2.500000e+00
VarDecl col:7 k5 'float' cinit
  CStyleCastExpr 'float' <FloatingCast>
    FloatingLiteral 'double' 2.500000e+00
VarDecl col:7 k6 '_Bool' cinit
  CStyleCastExpr '_Bool' <PointerToBoolean>
    UnaryOperator 'int *' prefix '&' cannot overflow
      DeclRefExpr 'int' lvalue Var 'g' 'int'
VarDecl col:7 k7 'void *' cinit
  CStyleCastExpr 'void *' <BitCast>
    UnaryOperator 'int *' prefix '&' cannot overflow
      DeclRefExpr 'int' lvalue Var 'g' 'int'
VarDecl col:12 k8 'const int *' cinit
  CStyleCastExpr 'const int *' <NoOp>
    UnaryOperator 'int *' prefix '&' cannot overflow
      DeclRefExpr 'int' lvalue Var 'g' 'int'
VarDecl col:5 k9 'int' cinit
  ImplicitCastExpr 'int' <IntegralCast>
    UnaryExprOrTypeTraitExpr 'unsigned long' sizeof
      ParenExpr 'void'
        CStyleCastExpr 'void' <ToVoid>
          ImplicitCastExpr 'struct S' <LValueToRValue> part_of_explicit_cast
            DeclRefExpr 'struct S' lvalue Var 's' 'struct S' non_odr_use_unevaluated
```

### 7. _Generic, compound literals, string literals

#### 7.01 _Generic: selection, lvalue conversion of the controlling expression, value category
```c
int i; const int ci; int a[3]; void f(void); char c; struct S { int m; } s;
int g1[_Generic(i, int: 1, default: 2)];
int g2[_Generic(ci, int: 1, const int: 2, default: 3)];
int g3[_Generic(a, int *: 1, default: 2)];
int g4[_Generic(f, void (*)(void): 1, default: 2)];
int g5[_Generic('a', char: 1, int: 2)];
int g6[_Generic(c + 0, char: 1, int: 2)];
int g7[_Generic(s, struct S: 1)];
int g8[_Generic(1.0f, float: 1, double: 2)];
typedef __typeof__(_Generic(1, int: 2L, default: 'c')) T1;
int g9 = sizeof(_Generic(i, int: i, default: 0) = 1);
int g10 = sizeof(_Generic(i, int: 1, default: 0) = 1);
```
```
t.c:3:35: warning: due to lvalue conversion of the controlling expression, association of type 'const int' will never be selected because it is qualified [-Wunreachable-code-generic-assoc]  <warn_unreachable_association:Warning>
t.c:11:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:12:50: error: expression is not assignable  <err_typecheck_expression_not_modifiable_lvalue:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 referenced i 'int'
VarDecl col:18 referenced ci 'const int'
VarDecl col:26 referenced a 'int[3]'
FunctionDecl col:37 referenced f 'void (void)'
VarDecl col:51 referenced c 'char'
RecordDecl col:61 struct S definition
  FieldDecl col:69 m 'int'
VarDecl col:74 referenced s 'struct S'
VarDecl col:5 g1 'int[1]'
VarDecl col:5 g2 'int[1]'
VarDecl col:5 g3 'int[1]'
VarDecl col:5 g4 'int[1]'
VarDecl col:5 g5 'int[2]'
VarDecl col:5 g6 'int[2]'
VarDecl col:5 g7 'int[1]'
VarDecl col:5 g8 'int[1]'
TypedefDecl col:56 T1 'typeof (_Generic(1, int: 2L, default: 'c'))':'long'
VarDecl col:5 g9 'int' cinit
VarDecl col:5 g10 'int' cinit
```

#### 7.02 _Generic errors: no match, duplicates, incomplete / function / VM types
```c
int i; struct I; int n;
int e1 = _Generic(1.0f, int: 1);
int e2 = _Generic(i, int: 1, int: 2);
int e3 = _Generic(i, int: 1, signed: 2);
int e4 = _Generic(i, default: 1, default: 2);
int e5 = _Generic(i, void: 1, default: 2);
int e6 = _Generic(i, int(void): 1, default: 2);
int e7 = _Generic(i, struct I: 1, default: 2);
int e8 = _Generic(i, int[]: 1, default: 2);
int e9 = _Generic(i, long: 1, unsigned: 2);
int e10 = _Generic(i, int: 1, float: 1 + (struct I *)0);
int e11 = _Generic(i, char: 1, signed char: 2, unsigned char: 3, int: 4);
```
```
t.c:2:19: error: controlling expression type 'float' not compatible with any generic association type  <err_generic_sel_no_match:Error>
t.c:3:30: error: type 'int' in generic association compatible with previously specified type 'int'  <err_assoc_compatible_types:Error>
t.c:3:22: note: compatible type 'int' specified here  <note_compat_assoc:Note>
t.c:4:30: error: type 'int' in generic association compatible with previously specified type 'int'  <err_assoc_compatible_types:Error>
t.c:4:22: note: compatible type 'int' specified here  <note_compat_assoc:Note>
t.c:5:34: error: duplicate default generic association  <err_duplicate_default_assoc:Error>
t.c:5:22: note: previous default generic association is here  <note_previous_default_assoc:Note>
t.c:6:22: error: type 'void' in generic association incomplete  <err_assoc_type_incomplete:Error>
t.c:7:22: error: type 'int (void)' in generic association not an object type  <err_assoc_type_nonobject:Error>
t.c:8:22: error: type 'struct I' in generic association incomplete  <err_assoc_type_incomplete:Error>
t.c:9:22: error: type 'int[]' in generic association incomplete  <err_assoc_type_incomplete:Error>
t.c:10:19: error: controlling expression type 'int' not compatible with any generic association type  <err_generic_sel_no_match:Error>
t.c:11:40: error: arithmetic on a pointer to an incomplete type 'struct I'  <err_typecheck_arithmetic_incomplete_or_sizeless_type:Error>
t.c:1:15: note: forward declaration of 'struct I'  <note_forward_declaration:Note>
```
-pedantic: same.

#### 7.03 _Generic: associations that can never be selected (qualified, array, function types)
```c
int i;
int w1 = _Generic(i, const int: 1, default: 2);
int w2 = _Generic(i, int[3]: 1, default: 2);
int w3 = _Generic(i, volatile int: 1, int: 2);
int w4 = _Generic(i, int *const: 1, default: 2);
```
```
t.c:2:28: warning: due to lvalue conversion of the controlling expression, association of type 'const int' will never be selected because it is qualified [-Wunreachable-code-generic-assoc]  <warn_unreachable_association:Warning>
t.c:3:22: warning: due to lvalue conversion of the controlling expression, association of type 'int[3]' will never be selected because it is of array type [-Wunreachable-code-generic-assoc]  <warn_unreachable_association:Warning>
t.c:4:31: warning: due to lvalue conversion of the controlling expression, association of type 'volatile int' will never be selected because it is qualified [-Wunreachable-code-generic-assoc]  <warn_unreachable_association:Warning>
t.c:5:22: warning: due to lvalue conversion of the controlling expression, association of type 'int *const' will never be selected because it is qualified [-Wunreachable-code-generic-assoc]  <warn_unreachable_association:Warning>
```
-pedantic: same.

#### 7.04 _Generic: C99 -pedantic, type operand (Clang extension), constant-ness
```c
int i;
int x1 = _Generic(i, int: 1);
int x2 = _Generic(int, int: 1, default: 2);
enum { E = _Generic(i, int: 3) };
int x3 = _Generic(i, int: i);
```
```
t.c:5:27: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
```
-pedantic adds:
```
t.c:3:19: warning: passing a type argument as the first operand to '_Generic' is a Clang extension [-Wgeneric-type-extension]  <ext_generic_with_type_arg:Extension>
```
-pedantic-errors makes errors of: `3:19 passing a type argument as the first operand to '_Generic' is a Clang extension [-Wgeneric-type-extension]`
`-std=c99 -pedantic`:
```
t.c:2:10: warning: '_Generic' is a C11 extension [-Wc11-extensions]  <ext_c11_feature:Extension>
t.c:3:10: warning: '_Generic' is a C11 extension [-Wc11-extensions]  <ext_c11_feature:Extension>
t.c:3:19: warning: passing a type argument as the first operand to '_Generic' is a Clang extension [-Wgeneric-type-extension]  <ext_generic_with_type_arg:Extension>
t.c:4:12: warning: '_Generic' is a C11 extension [-Wc11-extensions]  <ext_c11_feature:Extension>
t.c:5:10: warning: '_Generic' is a C11 extension [-Wc11-extensions]  <ext_c11_feature:Extension>
t.c:5:27: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
```

#### 7.05 compound literals at file scope: static storage, constant-ness
```c
int n;
int *p1 = (int[]){1, 2, 3};
int *p2 = &(int){5};
int x1 = (int){5};
struct S { int a, b; } s1 = (struct S){1, 2};
int y1 = ((int[]){1, 2})[1];
int *p3 = (int[]){n};
const char *p4 = (const char[]){"abc"};
int x2 = ((struct S){1, 2}).b;
int *p5 = (int[2]){1, 2, 3};
int arr[] = (int[]){1, 2};
int x3[((int[]){1, 2})[1]];
typedef __typeof__((int[]){1, 2, 3}) T1;
typedef __typeof__((const int){1}) T2;
```
```
t.c:6:10: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:7:19: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:10:26: warning: excess elements in array initializer [-Wexcess-initializers]  <ext_excess_initializers:ExtWarn>
t.c:12:5: error: variable length array declaration not allowed at file scope  <err_vla_decl_in_file_scope:Error>
```
-pedantic adds:
```
t.c:11:5: warning: initialization of an array of type 'int[]' from a compound literal of type 'int[2]' is a GNU extension [-Wgnu-compound-literal-initializer]  <ext_array_init_copy:Extension>
```
-pedantic-errors makes errors of: `10:26 excess elements in array initializer [-Wexcess-initializers]`; `11:5 initialization of an array of type 'int[]' from a compound literal of type 'int[2]' is a GNU extension [-Wgnu-compound-literal-initializer]`
AST:
```
VarDecl col:5 used n 'int'
VarDecl col:6 p1 'int *' cinit
  ImplicitCastExpr 'int *' <ArrayToPointerDecay>
    CompoundLiteralExpr 'int[3]' lvalue
      InitListExpr 'int[3]'
        ConstantExpr 'int'
          IntegerLiteral 'int' 1
        ConstantExpr 'int'
          IntegerLiteral 'int' 2
        ConstantExpr 'int'
          IntegerLiteral 'int' 3
VarDecl col:6 p2 'int *' cinit
  UnaryOperator 'int *' prefix '&' cannot overflow
    CompoundLiteralExpr 'int' lvalue
      InitListExpr 'int'
        ConstantExpr 'int'
          IntegerLiteral 'int' 5
VarDecl col:5 x1 'int' cinit
  ImplicitCastExpr 'int' <LValueToRValue>
    CompoundLiteralExpr 'int' lvalue
      InitListExpr 'int'
        ConstantExpr 'int'
          IntegerLiteral 'int' 5
RecordDecl col:8 struct S definition
  FieldDecl col:16 a 'int'
  FieldDecl col:19 referenced b 'int'
VarDecl col:24 s1 'struct S' cinit
  ImplicitCastExpr 'struct S' <LValueToRValue>
    CompoundLiteralExpr 'struct S' lvalue
      InitListExpr 'struct S'
        ConstantExpr 'int'
          IntegerLiteral 'int' 1
        ConstantExpr 'int'
          IntegerLiteral 'int' 2
VarDecl col:5 y1 'int' cinit
  ImplicitCastExpr 'int' <LValueToRValue>
    ArraySubscriptExpr 'int' lvalue
      ImplicitCastExpr 'int *' <ArrayToPointerDecay>
        ParenExpr 'int[2]' lvalue
          CompoundLiteralExpr 'int[2]' lvalue
            InitListExpr 'int[2]'
              ConstantExpr 'int'
                IntegerLiteral 'int' 1
              ConstantExpr 'int'
                IntegerLiteral 'int' 2
      IntegerLiteral 'int' 1
VarDecl col:6 p3 'int *'
VarDecl col:13 p4 'const char *' cinit
  ImplicitCastExpr 'const char *' <ArrayToPointerDecay>
    CompoundLiteralExpr 'const char[4]' lvalue
      InitListExpr 'const char[4]'
        ConstantExpr 'const char[4]'
          StringLiteral 'const char[4]' "abc"
VarDecl col:5 x2 'int' cinit
  ImplicitCastExpr 'int' <LValueToRValue>
    MemberExpr 'int' lvalue .b
      ParenExpr 'struct S' lvalue
        CompoundLiteralExpr 'struct S' lvalue
          InitListExpr 'struct S'
            ConstantExpr 'int'
              IntegerLiteral 'int' 1
            ConstantExpr 'int'
              IntegerLiteral 'int' 2
VarDecl col:6 p5 'int *' cinit
  ImplicitCastExpr 'int *' <ArrayToPointerDecay>
    CompoundLiteralExpr 'int[2]' lvalue
      InitListExpr 'int[2]'
        ConstantExpr 'int'
          IntegerLiteral 'int' 1
        ConstantExpr 'int'
          IntegerLiteral 'int' 2
VarDecl col:5 arr 'int[2]' cinit
  CompoundLiteralExpr 'int[2]'
    InitListExpr 'int[2]'
      ConstantExpr 'int'
        IntegerLiteral 'int' 1
      ConstantExpr 'int'
        IntegerLiteral 'int' 2
VarDecl col:5 invalid x3 'int[((int[2]){1, 2})[1]]'
TypedefDecl col:38 T1 'typeof ((int[3]){1, 2, 3})':'int[3]'
  TypeOfExprType 'typeof ((int[3]){1, 2, 3})' sugar
    ParenExpr 'int[3]' lvalue
      CompoundLiteralExpr 'int[3]' lvalue
        InitListExpr 'int[3]'
          ConstantExpr 'int'
            IntegerLiteral 'int' 1
          ConstantExpr 'int'
            IntegerLiteral 'int' 2
          ConstantExpr 'int'
            IntegerLiteral 'int' 3
    ConstantArrayType 'int[3]' 3 
      BuiltinType 'int'
TypedefDecl col:36 T2 'typeof ((const int){1})':'const int'
  TypeOfExprType 'typeof ((const int){1})' sugar
    ParenExpr 'const int' lvalue
      CompoundLiteralExpr 'const int' lvalue
        InitListExpr 'int'
          ConstantExpr 'int'
            IntegerLiteral 'int' 1
    QualType 'const int' const
      BuiltinType 'int'
```

#### 7.06 compound literals: invalid types; C89 -pedantic
```c
int n;
int z1 = sizeof((int[n]){0});
int z2 = sizeof((void){0});
int z3 = sizeof((int(void)){0});
int z4 = sizeof((struct I){0});
int z5 = sizeof((int[]){});
int z6 = sizeof((int){});
int *z7 = (int[]){1};
```
```
t.c:2:17: error: variable-sized object may not be initialized  <err_variable_object_no_init:Error>
t.c:3:17: error: variable has incomplete type 'void'  <err_typecheck_decl_incomplete_type:Error>
t.c:4:28: error: illegal initializer type 'int (void)'  <err_illegal_initializer_type:Error>
t.c:5:17: error: variable has incomplete type 'struct I'  <err_typecheck_decl_incomplete_type:Error>
t.c:5:25: note: forward declaration of 'struct I'  <note_forward_declaration:Note>
```
-pedantic adds:
```
t.c:6:24: warning: use of an empty initializer is a C23 extension [-Wc23-extensions]  <ext_c_empty_initializer:Extension>
t.c:6:24: warning: zero size arrays are an extension [-Wzero-length-array]  <ext_typecheck_zero_array_size:Extension>
t.c:7:22: warning: use of an empty initializer is a C23 extension [-Wc23-extensions]  <ext_c_empty_initializer:Extension>
```
-pedantic-errors makes errors of: `6:24 use of an empty initializer is a C23 extension [-Wc23-extensions]`; `6:24 zero size arrays are an extension [-Wzero-length-array]`; `7:22 use of an empty initializer is a C23 extension [-Wc23-extensions]`
`-std=c89 -pedantic`:
```
t.c:2:22: warning: variable length arrays are a C99 feature [-Wvla-extension]  <ext_vla:Extension>
t.c:2:17: warning: compound literals are a C99-specific feature [-Wc99-extensions]  <ext_c99_compound_literal:Extension>
t.c:2:17: error: variable-sized object may not be initialized  <err_variable_object_no_init:Error>
t.c:3:17: warning: compound literals are a C99-specific feature [-Wc99-extensions]  <ext_c99_compound_literal:Extension>
t.c:3:17: error: variable has incomplete type 'void'  <err_typecheck_decl_incomplete_type:Error>
t.c:4:17: warning: compound literals are a C99-specific feature [-Wc99-extensions]  <ext_c99_compound_literal:Extension>
t.c:4:28: error: illegal initializer type 'int (void)'  <err_illegal_initializer_type:Error>
t.c:5:17: warning: compound literals are a C99-specific feature [-Wc99-extensions]  <ext_c99_compound_literal:Extension>
t.c:5:17: error: variable has incomplete type 'struct I'  <err_typecheck_decl_incomplete_type:Error>
t.c:5:25: note: forward declaration of 'struct I'  <note_forward_declaration:Note>
t.c:6:17: warning: compound literals are a C99-specific feature [-Wc99-extensions]  <ext_c99_compound_literal:Extension>
t.c:6:24: warning: use of an empty initializer is a C23 extension [-Wc23-extensions]  <ext_c_empty_initializer:Extension>
t.c:6:24: warning: zero size arrays are an extension [-Wzero-length-array]  <ext_typecheck_zero_array_size:Extension>
t.c:7:17: warning: compound literals are a C99-specific feature [-Wc99-extensions]  <ext_c99_compound_literal:Extension>
t.c:7:22: warning: use of an empty initializer is a C23 extension [-Wc23-extensions]  <ext_c_empty_initializer:Extension>
t.c:8:11: warning: compound literals are a C99-specific feature [-Wc99-extensions]  <ext_c99_compound_literal:Extension>
```

#### 7.07 string literals: types, pointer initialization, subscripting at file scope
```c
typedef __typeof__("ab") T1;
typedef __typeof__(L"ab") T2;
typedef __typeof__(u"ab") T3;
typedef __typeof__(U"ab") T4;
typedef __typeof__(u8"ab") T5;
typedef __typeof__("a" "b") T6;
char *p = "x";
const char *q = "x";
int *ip = "x";
unsigned char *up = "x";
signed char *sp = "x";
char c = "abc"[1];
char d = *"abc";
int k[sizeof "abc"];
int k2["abc"[1]];
void *v = "x";
const __WCHAR_TYPE__ *w = L"x";
unsigned short *u16 = u"x";
char *pw = L"x";
```
```
t.c:9:6: warning: incompatible pointer types initializing 'int *' with an expression of type 'char[2]' [-Wincompatible-pointer-types]  <ext_typecheck_convert_incompatible_pointer:ExtWarn>
t.c:10:16: warning: initializing 'unsigned char *' with an expression of type 'char[2]' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not [-Wpointer-sign]  <ext_typecheck_convert_incompatible_pointer_sign:ExtWarn>
t.c:11:14: warning: initializing 'signed char *' with an expression of type 'char[2]' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not [-Wpointer-sign]  <ext_typecheck_convert_incompatible_pointer_sign:ExtWarn>
t.c:15:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]  <ext_vla_folded_to_constant:ExtWarn>
t.c:19:7: warning: incompatible pointer types initializing 'char *' with an expression of type 'int[2]' [-Wincompatible-pointer-types]  <ext_typecheck_convert_incompatible_pointer:ExtWarn>
```
-pedantic: same.
-pedantic-errors makes errors of: `9:6 incompatible pointer types initializing 'int *' with an expression of type 'char[2]' [-Wincompatible-pointer-types]`; `10:16 initializing 'unsigned char *' with an expression of type 'char[2]' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not [-Wpointer-sign]`; `11:14 initializing 'signed char *' with an expression of type 'char[2]' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not [-Wpointer-sign]`; `15:5 variable length array folded to constant array as an extension [-Wgnu-folding-constant]`; `19:7 incompatible pointer types initializing 'char *' with an expression of type 'int[2]' [-Wincompatible-pointer-types]`
`--target=aarch64-linux-gnu` differs from x86_64-linux-gnu:
```
- t.c:19:7: warning: incompatible pointer types initializing 'char *' with an expression of type 'int[2]' [-Wincompatible-pointer-types]  <ext_typecheck_convert_incompatible_pointer:ExtWarn>
+ t.c:19:7: warning: incompatible pointer types initializing 'char *' with an expression of type 'unsigned int[2]' [-Wincompatible-pointer-types]  <ext_typecheck_convert_incompatible_pointer:ExtWarn>
```
`--target=arm64-apple-macos`: same.
`--target=x86_64-apple-macos`: same.
`-Wwrite-strings`:
```
t.c:7:7: warning: initializing 'char *' with an expression of type 'const char[2]' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]  <ext_typecheck_convert_discards_qualifiers:ExtWarn>
t.c:9:6: warning: incompatible pointer types initializing 'int *' with an expression of type 'const char[2]' [-Wincompatible-pointer-types]  <ext_typecheck_convert_incompatible_pointer:ExtWarn>
t.c:10:16: warning: initializing 'unsigned char *' with an expression of type 'const char[2]' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]  <ext_typecheck_convert_discards_qualifiers:ExtWarn>
t.c:11:14: warning: initializing 'signed char *' with an expression of type 'const char[2]' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]  <ext_typecheck_convert_discards_qualifiers:ExtWarn>
t.c:15:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]  <ext_vla_folded_to_constant:ExtWarn>
t.c:16:7: warning: initializing 'void *' with an expression of type 'const char[2]' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]  <ext_typecheck_convert_discards_qualifiers:ExtWarn>
t.c:18:17: warning: initializing 'unsigned short *' with an expression of type 'const unsigned short[2]' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]  <ext_typecheck_convert_discards_qualifiers:ExtWarn>
t.c:19:7: warning: incompatible pointer types initializing 'char *' with an expression of type 'const int[2]' [-Wincompatible-pointer-types]  <ext_typecheck_convert_incompatible_pointer:ExtWarn>
```
AST:
```
TypedefDecl col:26 T1 'typeof ("ab")':'char[3]'
TypedefDecl col:27 T2 'typeof (L"ab")':'int[3]'
TypedefDecl col:27 T3 'typeof (u"ab")':'unsigned short[3]'
TypedefDecl col:27 T4 'typeof (U"ab")':'unsigned int[3]'
TypedefDecl col:28 T5 'typeof (u8"ab")':'char[3]'
TypedefDecl col:29 T6 'typeof ("ab")':'char[3]'
VarDecl col:7 p 'char *' cinit
VarDecl col:13 q 'const char *' cinit
VarDecl col:6 ip 'int *' cinit
VarDecl col:16 up 'unsigned char *' cinit
VarDecl col:14 sp 'signed char *' cinit
VarDecl col:6 c 'char' cinit
VarDecl col:6 d 'char' cinit
VarDecl col:5 k 'int[4]'
VarDecl col:5 k2 'int[98]'
VarDecl col:7 v 'void *' cinit
VarDecl col:23 w 'const int *' cinit
VarDecl col:17 u16 'unsigned short *' cinit
VarDecl col:7 pw 'char *' cinit
```

### 8. Builtins and GNU expression forms

#### 8.01 __builtin_offsetof: valid forms and values, result type
```c
struct S { int a; int b[4]; struct { int x; } in; struct { int y; }; char c; int fam[]; };
union U { char c; double d; };
int o1[__builtin_offsetof(struct S, b)];
int o2[__builtin_offsetof(struct S, b[2])];
int o3[__builtin_offsetof(struct S, in.x)];
int o4[__builtin_offsetof(struct S, y)];
int o5[__builtin_offsetof(struct S, fam[3])];
int o6[__builtin_offsetof(union U, d) + 1];
int o7[__builtin_offsetof(struct S, b[-1]) + 1];
int o8[__builtin_offsetof(struct S, b[10])];
typedef __typeof__(__builtin_offsetof(struct S, a)) T1;
enum { E = __builtin_offsetof(struct S, c) };
_Static_assert(__builtin_offsetof(struct S, c) == 32, "");
```
```
t.c:13:16: error: static assertion failed due to requirement '__builtin_offsetof(struct S, c) == 32':   <err_static_assert_requirement_failed:Error>
t.c:13:48: note: expression evaluates to '28 == 32'  <note_expr_evaluates_to:Note>
```
-pedantic: same.
`--target=aarch64-linux-gnu`: same.
`--target=arm64-apple-macos`: same.
`--target=x86_64-apple-macos`: same.
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 a 'int'
  FieldDecl col:23 b 'int[4]'
  RecordDecl col:29 struct definition
  FieldDecl col:47 in 'struct (unnamed struct at t.c:1:29)':'struct S::(unnamed at t.c:1:29)'
  RecordDecl col:51 struct definition
  FieldDecl col:51 implicit 'struct S::(anonymous at t.c:1:51)'
  IndirectFieldDecl col:64 implicit y 'int'
  FieldDecl col:75 c 'char'
  FieldDecl col:82 fam 'int[]'
RecordDecl col:7 union U definition
  FieldDecl col:16 c 'char'
  FieldDecl col:26 d 'double'
VarDecl col:5 o1 'int[4]'
VarDecl col:5 o2 'int[12]'
VarDecl col:5 o3 'int[20]'
VarDecl col:5 o4 'int[24]'
VarDecl col:5 o5 'int[44]'
VarDecl col:5 o6 'int[1]'
VarDecl col:5 o7 'int[1]'
VarDecl col:5 o8 'int[44]'
TypedefDecl col:53 T1 'typeof (__builtin_offsetof(struct S, a))':'unsigned long'
EnumDecl col:1
  EnumConstantDecl col:8 E 'int'
StaticAssertDecl col:1
```

#### 8.02 __builtin_offsetof: errors
```c
struct S { int a; int b[4]; int bf : 3; struct { int x; } in; }; int i;
int e1 = __builtin_offsetof(struct S, bf);
int e2 = __builtin_offsetof(struct S, nope);
int e3 = __builtin_offsetof(int, a);
int e4 = __builtin_offsetof(struct I, a);
int e5 = __builtin_offsetof(struct S, b[i]);
int e6 = __builtin_offsetof(struct S, a.x);
int e7 = __builtin_offsetof(struct S, a[0]);
int e8 = __builtin_offsetof(struct S, in.x[0]);
int e9 = __builtin_offsetof(struct S, b[1.0]);
int e10 = __builtin_offsetof(struct S, );
int e11 = __builtin_offsetof(struct S, ->a);
int e12 = __builtin_offsetof(struct T { int q; int r; }, r);
int e13 = __builtin_offsetof(struct S *, a);
int e14 = __builtin_offsetof(struct S, b[i]) + 0;
int e15[__builtin_offsetof(struct S, b[i])];
```
```
t.c:2:39: error: cannot compute offset of bit-field 'bf'  <err_offsetof_bitfield:Error>
t.c:1:33: note: bit-field is declared here  <note_bitfield_decl:Note>
t.c:3:10: error: no member named 'nope' in 'S'  <err_no_member:Error>
t.c:4:10: error: offsetof requires struct, union, or class type, 'int' invalid  <err_offsetof_record_type:Error>
t.c:5:10: error: offsetof of incomplete type 'struct I'  <err_offsetof_incomplete_type:Error>
t.c:5:36: note: forward declaration of 'struct I'  <note_forward_declaration:Note>
t.c:6:10: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:7:41: error: offsetof requires struct, union, or class type, 'int' invalid  <err_offsetof_record_type:Error>
t.c:8:42: error: offsetof requires array type, 'int' invalid  <err_offsetof_array_type:Error>
t.c:9:45: error: offsetof requires array type, 'int' invalid  <err_offsetof_array_type:Error>
t.c:10:41: error: array subscript is not an integer  <err_typecheck_subscript_not_integer:Error>
t.c:11:40: error: expected identifier  <err_expected_unqualified_id:Error>
t.c:12:40: error: expected identifier  <err_expected_unqualified_id:Error>
t.c:14:11: error: offsetof requires struct, union, or class type, 'struct S *' invalid  <err_offsetof_record_type:Error>
t.c:15:11: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:16:5: error: variable length array declaration not allowed at file scope  <err_vla_decl_in_file_scope:Error>
```
-pedantic adds:
```
t.c:13:37: warning: defining a type within '__builtin_offsetof' is a Clang extension [-Wgnu-offsetof-extensions]  <ext_type_defined_in_offsetof:Extension>
```
-pedantic-errors makes errors of: `13:37 defining a type within '__builtin_offsetof' is a Clang extension [-Wgnu-offsetof-extensions]`

#### 8.03 GNU statement expression at file scope
```c
int x = ({ 1; });
int y = sizeof(({ 1; }));
int z[({ 2; })];
typedef __typeof__(({ 1; })) T;
```
```
t.c:1:9: error: statement expression not allowed at file scope  <err_stmtexpr_file_scope:Error>
t.c:2:16: error: statement expression not allowed at file scope  <err_stmtexpr_file_scope:Error>
t.c:3:7: error: statement expression not allowed at file scope  <err_stmtexpr_file_scope:Error>
t.c:4:20: error: statement expression not allowed at file scope  <err_stmtexpr_file_scope:Error>
```
-pedantic adds:
```
t.c:1:10: warning: use of GNU statement expression extension [-Wgnu-statement-expression]  <ext_gnu_statement_expr:Extension>
t.c:2:17: warning: use of GNU statement expression extension [-Wgnu-statement-expression]  <ext_gnu_statement_expr:Extension>
t.c:3:8: warning: use of GNU statement expression extension [-Wgnu-statement-expression]  <ext_gnu_statement_expr:Extension>
t.c:4:21: warning: use of GNU statement expression extension [-Wgnu-statement-expression]  <ext_gnu_statement_expr:Extension>
```
-pedantic-errors makes errors of: `1:10 use of GNU statement expression extension [-Wgnu-statement-expression]`; `2:17 use of GNU statement expression extension [-Wgnu-statement-expression]`; `3:8 use of GNU statement expression extension [-Wgnu-statement-expression]`; `4:21 use of GNU statement expression extension [-Wgnu-statement-expression]`

#### 8.04 __builtin_types_compatible_p
```c
enum E { A } e; enum F { B = -1 } f;
int t1[__builtin_types_compatible_p(int, signed)];
int t2[__builtin_types_compatible_p(int, const int) + 1];
int t3[__builtin_types_compatible_p(int[], int[3]) + 1];
int t4[__builtin_types_compatible_p(char, signed char) + 1];
int t5[__builtin_types_compatible_p(long, long long) + 1];
int t6[__builtin_types_compatible_p(enum E, unsigned) + 1];
int t7[__builtin_types_compatible_p(enum F, int) + 1];
int t8[__builtin_types_compatible_p(int *, const int *) + 1];
int t9[__builtin_types_compatible_p(__typeof__(e), enum E) + 1];
int t10[__builtin_types_compatible_p(int (*)(), int (*)(int)) + 1];
int t11[__builtin_types_compatible_p(void, void) + 1];
typedef __typeof__(__builtin_types_compatible_p(int, int)) T1;
int t12 = __builtin_types_compatible_p(int, 1);
```
```
t.c:14:45: error: expected a type  <err_expected_type:Error>
```
-pedantic adds:
```
t.c:11:45: warning: a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]  <warn_strict_prototypes:Extension>
      fix-it:{11:46-11:46}:"void"
```
-pedantic-errors makes errors of: `11:45 a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`
AST:
```
EnumDecl col:6 E
  EnumConstantDecl col:10 A 'int'
VarDecl col:14 referenced e 'enum E'
EnumDecl col:22 F
  EnumConstantDecl col:26 B 'int'
VarDecl col:35 f 'enum F'
VarDecl col:5 t1 'int[1]'
VarDecl col:5 t2 'int[2]'
VarDecl col:5 t3 'int[2]'
VarDecl col:5 t4 'int[1]'
VarDecl col:5 t5 'int[1]'
VarDecl col:5 t6 'int[2]'
VarDecl col:5 t7 'int[2]'
VarDecl col:5 t8 'int[1]'
VarDecl col:5 t9 'int[2]'
VarDecl col:5 t10 'int[2]'
VarDecl col:5 t11 'int[2]'
TypedefDecl col:60 T1 'typeof (__builtin_types_compatible_p(int, int))':'int'
VarDecl col:5 t12 'int'
```

#### 8.05 __builtin_choose_expr
```c
int i, j; struct S { int m; };
typedef __typeof__(__builtin_choose_expr(1, 2, 3.0)) T1;
typedef __typeof__(__builtin_choose_expr(0, 2, 3.0)) T2;
int c1[__builtin_choose_expr(1, 2, 3.0)];
int c2 = __builtin_choose_expr(i, 1, 2);
int c3 = __builtin_choose_expr(1, 1, (struct S *)0 + 1.0);
int c4 = sizeof(__builtin_choose_expr(1, i, j) = 1);
int c5 = __builtin_choose_expr(2.0, 1, 2);
```
```
t.c:5:32: error: '__builtin_choose_expr' requires a constant expression  <err_typecheck_choose_expr_requires_constant:Error>
t.c:6:52: error: invalid operands to binary expression ('struct S *' and 'double')  <err_typecheck_invalid_operands:Error>
t.c:7:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
t.c:8:32: error: '__builtin_choose_expr' requires a constant expression  <err_typecheck_choose_expr_requires_constant:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 used i 'int'
VarDecl col:8 referenced j 'int'
RecordDecl col:18 struct S definition
  FieldDecl col:26 m 'int'
TypedefDecl col:54 T1 'typeof (__builtin_choose_expr(1, 2, 3.))':'int'
TypedefDecl col:54 T2 'typeof (__builtin_choose_expr(0, 2, 3.))':'double'
VarDecl col:5 c1 'int[2]'
VarDecl col:5 c2 'int'
VarDecl col:5 c3 'int' cinit
VarDecl col:5 c4 'int' cinit
VarDecl col:5 c5 'int'
```

#### 8.06 __builtin_constant_p, __builtin_expect, __builtin_classify_type
```c
int i; int *p; struct S { int m; } s; double d; _Complex double cd; enum E { X } e; int a[2]; void f(void); union U { int x; } u; _Bool b; char c;
int k1[__builtin_constant_p(1) + 1];
int k2[__builtin_constant_p(i) + 1];
int k3 = __builtin_constant_p(&i);
int k4[__builtin_constant_p("abc") + 1];
int x1[__builtin_expect(4, 0)];
long x2 = __builtin_expect(i, 1);
long x3 = __builtin_expect(p, 1);
enum { CT0 = __builtin_classify_type(0), CT1 = __builtin_classify_type(c), CT2 = __builtin_classify_type(e), CT3 = __builtin_classify_type(b), CT4 = __builtin_classify_type(p), CT5 = __builtin_classify_type(d), CT6 = __builtin_classify_type(cd), CT7 = __builtin_classify_type(s), CT8 = __builtin_classify_type(u), CT9 = __builtin_classify_type(a), CT10 = __builtin_classify_type(f), CT11 = __builtin_classify_type("x"), CT12 = __builtin_classify_type((void)0) };
```
```
t.c:7:11: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:8:28: error: incompatible pointer to integer conversion passing 'int *' to parameter of type 'long' [-Wint-conversion]  <ext_typecheck_convert_pointer_int:ExtWarn+DefaultError>
t.c:8:11: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 used i 'int'
VarDecl col:13 used p 'int *'
RecordDecl col:23 struct S definition
  FieldDecl col:31 m 'int'
VarDecl col:36 used s 'struct S'
VarDecl col:46 used d 'double'
VarDecl col:65 used cd '_Complex double'
EnumDecl col:74 E
  EnumConstantDecl col:78 X 'int'
VarDecl col:82 used e 'enum E'
VarDecl col:89 used a 'int[2]'
FunctionDecl col:100 used f 'void (void)'
RecordDecl col:115 union U definition
  FieldDecl col:123 x 'int'
VarDecl col:128 used u 'union U'
VarDecl col:137 used b '_Bool'
VarDecl col:145 used c 'char'
VarDecl col:5 k1 'int[2]'
VarDecl col:5 k2 'int[1]'
VarDecl col:5 k3 'int' cinit
VarDecl col:5 k4 'int[2]'
VarDecl col:5 x1 'int[4]'
VarDecl col:6 x2 'long' cinit
VarDecl col:6 x3 'long' cinit
EnumDecl col:1
  EnumConstantDecl col:8 CT0 'int'
  EnumConstantDecl col:42 CT1 'int'
  EnumConstantDecl col:76 CT2 'int'
  EnumConstantDecl col:110 CT3 'int'
  EnumConstantDecl col:144 CT4 'int'
  EnumConstantDecl col:178 CT5 'int'
  EnumConstantDecl col:212 CT6 'int'
  EnumConstantDecl col:247 CT7 'int'
  EnumConstantDecl col:281 CT8 'int'
  EnumConstantDecl col:315 CT9 'int'
  EnumConstantDecl col:349 CT10 'int'
  EnumConstantDecl col:384 CT11 'int'
  EnumConstantDecl col:421 CT12 'int'
```

#### 8.07 other builtins usable in declarations: floating constants, __builtin_va_list, __builtin_strlen
```c
double h1 = __builtin_huge_val();
float h2 = __builtin_inff();
double h3 = __builtin_nan("");
long double h4 = __builtin_infl();
int h5[__builtin_strlen("abc")];
int h6 = __builtin_strlen("abc");
typedef __builtin_va_list VL;
int h7 = sizeof(__builtin_va_list);
double h8 = __builtin_inf();
```
```
(no diagnostics)
```
-pedantic: same.
`--target=aarch64-linux-gnu`: same.
`--target=arm64-apple-macos`: same.
`--target=x86_64-apple-macos`: same.
AST:
```
VarDecl col:8 h1 'double' cinit
VarDecl col:7 h2 'float' cinit
VarDecl col:8 h3 'double' cinit
VarDecl col:13 h4 'long double' cinit
VarDecl col:5 h5 'int[3]'
VarDecl col:5 h6 'int' cinit
TypedefDecl col:27 VL '__builtin_va_list':'struct __va_list_tag[1]'
VarDecl col:5 h7 'int' cinit
VarDecl col:8 h8 'double' cinit
```

### 9. Scalar initializers

#### 9.01 arithmetic conversions in initializers: which warnings are on by default
```c
int a = 1.5;
int b = 1e10;
char c = 300;
unsigned char uc = -1;
unsigned u = -1;
signed char sc = 200;
short s = 70000;
_Bool bo = 2;
_Bool bp = 0.5;
float f = 16777217;
float f2 = 1e40;
float f3 = 0.1;
int z = 2147483648;
unsigned uu = 4294967296;
int neg = -2147483649;
unsigned short us = -1;
char cc = 255;
char cc2 = 128;
char cc3 = -1;
double d = 1e400L;
float f4 = 16777216;
long long ll = 9007199254740993.0;
double d2 = 9007199254740993LL;
int a2 = -1.5;
unsigned ua = -1.5;
int a3 = 2.0;
_Bool bq = 1.0;
```
```
t.c:1:9: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1 [-Wliteral-conversion]  <warn_impcast_literal_float_to_integer:Warning>
t.c:2:9: warning: implicit conversion of out of range value from 'double' to 'int' is undefined [-Wliteral-conversion]  <warn_impcast_literal_float_to_integer_out_of_range:Warning>
t.c:3:10: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
t.c:6:18: warning: implicit conversion from 'int' to 'signed char' changes value from 200 to -56 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
t.c:7:11: warning: implicit conversion from 'int' to 'short' changes value from 70000 to 4464 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
t.c:9:12: warning: implicit conversion from 'double' to '_Bool' changes value from 0.5 to true [-Wliteral-conversion]  <warn_impcast_literal_float_to_integer:Warning>
t.c:10:11: warning: implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216 [-Wimplicit-const-int-float-conversion]  <warn_impcast_integer_float_precision_constant:Warning>
t.c:13:9: warning: implicit conversion from 'long' to 'int' changes value from 2147483648 to -2147483648 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
t.c:14:15: warning: implicit conversion from 'long' to 'unsigned int' changes value from 4294967296 to 0 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
t.c:15:11: warning: implicit conversion from 'long' to 'int' changes value from -2147483649 to 2147483647 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
t.c:17:11: warning: implicit conversion from 'int' to 'char' changes value from 255 to -1 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
t.c:18:12: warning: implicit conversion from 'int' to 'char' changes value from 128 to -128 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
t.c:23:13: warning: implicit conversion from 'long long' to 'double' changes value from 9007199254740993 to 9007199254740992 [-Wimplicit-const-int-float-conversion]  <warn_impcast_integer_float_precision_constant:Warning>
t.c:24:10: warning: implicit conversion from 'double' to 'int' changes value from -1.5 to -1 [-Wliteral-conversion]  <warn_impcast_literal_float_to_integer:Warning>
t.c:25:15: warning: implicit conversion of out of range value from 'double' to 'unsigned int' is undefined [-Wliteral-conversion]  <warn_impcast_literal_float_to_integer_out_of_range:Warning>
```
-pedantic: same.
`--target=aarch64-linux-gnu` differs from x86_64-linux-gnu:
```
- t.c:17:11: warning: implicit conversion from 'int' to 'char' changes value from 255 to -1 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
- t.c:18:12: warning: implicit conversion from 'int' to 'char' changes value from 128 to -128 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
```
`--target=arm64-apple-macos` differs from x86_64-linux-gnu:
```
+ t.c:20:12: warning: magnitude of floating-point constant too large for type 'long double'; maximum is 1.7976931348623157E+308 [-Wliteral-range]  <warn_float_overflow:Warning>
```
`--target=x86_64-apple-macos`: same.

#### 9.02 the same conversions with -Wconversion (and -Wall -Wextra)
```c
int a = 1.5;
char c = 300;
unsigned char uc = -1;
unsigned u = -1;
_Bool bo = 2;
float f = 16777217;
float f3 = 0.1;
int z = 2147483648;
double dd = 1.0;
float f5 = dd;
int i5 = dd;
long l5 = 1L;
int i6 = l5;
unsigned u6 = i6;
char c6 = i6;
float f6 = i6;
double d6 = l5;
_Bool b6 = i6;
enum E { X } e = 5;
enum F { Y } ef = X;
```
```
t.c:1:9: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1 [-Wliteral-conversion]  <warn_impcast_literal_float_to_integer:Warning>
t.c:2:10: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
t.c:6:11: warning: implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216 [-Wimplicit-const-int-float-conversion]  <warn_impcast_integer_float_precision_constant:Warning>
t.c:8:9: warning: implicit conversion from 'long' to 'int' changes value from 2147483648 to -2147483648 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
t.c:10:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:11:10: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:13:10: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:14:15: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:15:11: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:16:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:17:13: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:18:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:20:19: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum F' [-Wenum-conversion]  <warn_impcast_different_enum_types:Warning>
```
-pedantic: same.
`-Wconversion`:
```
t.c:1:9: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1 [-Wliteral-conversion]  <warn_impcast_literal_float_to_integer:Warning>
t.c:2:10: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
t.c:3:20: warning: implicit conversion changes signedness: 'int' to 'unsigned char' [-Wsign-conversion]  <warn_impcast_integer_sign:Warning+DefaultIgnore>
t.c:4:14: warning: implicit conversion changes signedness: 'int' to 'unsigned int' [-Wsign-conversion]  <warn_impcast_integer_sign:Warning+DefaultIgnore>
t.c:6:11: warning: implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216 [-Wimplicit-const-int-float-conversion]  <warn_impcast_integer_float_precision_constant:Warning>
t.c:7:12: warning: implicit conversion loses floating-point precision: 'double' to 'float' [-Wimplicit-float-conversion]  <warn_impcast_float_precision:Warning+DefaultIgnore>
t.c:8:9: warning: implicit conversion from 'long' to 'int' changes value from 2147483648 to -2147483648 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
t.c:10:12: warning: implicit conversion loses floating-point precision: 'double' to 'float' [-Wimplicit-float-conversion]  <warn_impcast_float_precision:Warning+DefaultIgnore>
t.c:10:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:11:10: warning: implicit conversion turns floating-point number into integer: 'double' to 'int' [-Wfloat-conversion]  <warn_impcast_float_integer:Warning+DefaultIgnore>
t.c:11:10: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:13:10: warning: implicit conversion loses integer precision: 'long' to 'int' [-Wshorten-64-to-32]  <warn_impcast_integer_64_32:Warning+DefaultIgnore>
t.c:13:10: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:14:15: warning: implicit conversion changes signedness: 'int' to 'unsigned int' [-Wsign-conversion]  <warn_impcast_integer_sign:Warning+DefaultIgnore>
t.c:14:15: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:15:11: warning: implicit conversion loses integer precision: 'int' to 'char' [-Wimplicit-int-conversion]  <warn_impcast_integer_precision:Warning+DefaultIgnore>
t.c:15:11: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:16:12: warning: implicit conversion from 'int' to 'float' may lose precision [-Wimplicit-int-float-conversion]  <warn_impcast_integer_float_precision:Warning+DefaultIgnore>
t.c:16:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:17:13: warning: implicit conversion from 'long' to 'double' may lose precision [-Wimplicit-int-float-conversion]  <warn_impcast_integer_float_precision:Warning+DefaultIgnore>
t.c:17:13: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:18:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:20:19: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum F' [-Wenum-conversion]  <warn_impcast_different_enum_types:Warning>
```
`-Wall -Wextra`:
```
t.c:1:9: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1 [-Wliteral-conversion]  <warn_impcast_literal_float_to_integer:Warning>
t.c:2:10: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
t.c:6:11: warning: implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216 [-Wimplicit-const-int-float-conversion]  <warn_impcast_integer_float_precision_constant:Warning>
t.c:8:9: warning: implicit conversion from 'long' to 'int' changes value from 2147483648 to -2147483648 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
t.c:10:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:11:10: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:13:10: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:14:15: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:15:11: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:16:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:17:13: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:18:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:20:19: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum F' [-Wenum-conversion]  <warn_impcast_different_enum_types:Warning>
```

#### 9.03 pointer initializers: null pointer constants, int-conversion, incompatible pointers
```c
int g; char gc; const int cg; long gl;
int *p1 = 0;
int *p2 = 1;
int *p3 = (1 - 1);
int *p4 = '\0';
int *p5 = 0L;
int *p6 = (void *)0;
int *p7 = (char)0;
int *p8 = 0.0;
int i2 = &g;
long l2 = &g;
_Bool bp2 = &g;
int *pp = &gc;
int *pc = &cg;
void *vp = &cg;
int *pf = 0 * 5;
int *pg = (0);
int *ph = 0u;
int *pk = (long)0;
int *pl = &gl;
double dd = &g;
void (*fp)(void) = 0;
void (*fq)(void) = (void *)0;
void (*fr)(void) = &g;
int *ps = 1 == 2;
int *pt = 1 > 2 ? 0 : 0;
```
```
t.c:3:6: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int' [-Wint-conversion]  <ext_typecheck_convert_int_pointer:ExtWarn+DefaultError>
t.c:4:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *' [-Wnon-literal-null-conversion]  <warn_non_literal_null_pointer:Warning>
t.c:5:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *' [-Wnon-literal-null-conversion]  <warn_non_literal_null_pointer:Warning>
t.c:8:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *' [-Wnon-literal-null-conversion]  <warn_non_literal_null_pointer:Warning>
t.c:9:6: error: initializing 'int *' with an expression of incompatible type 'double'  <err_typecheck_convert_incompatible:Error>
t.c:10:5: error: incompatible pointer to integer conversion initializing 'int' with an expression of type 'int *'; remove & [-Wint-conversion]  <ext_typecheck_convert_pointer_int:ExtWarn+DefaultError>
      fix-it:{10:10-10:11}:""
t.c:10:10: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:11:6: error: incompatible pointer to integer conversion initializing 'long' with an expression of type 'int *' [-Wint-conversion]  <ext_typecheck_convert_pointer_int:ExtWarn+DefaultError>
t.c:12:14: warning: address of 'g' will always evaluate to 'true' [-Wpointer-bool-conversion]  <warn_impcast_pointer_to_bool:Warning>
t.c:13:6: warning: incompatible pointer types initializing 'int *' with an expression of type 'char *' [-Wincompatible-pointer-types]  <ext_typecheck_convert_incompatible_pointer:ExtWarn>
t.c:14:6: warning: initializing 'int *' with an expression of type 'const int *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]  <ext_typecheck_convert_discards_qualifiers:ExtWarn>
t.c:15:7: warning: initializing 'void *' with an expression of type 'const int *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]  <ext_typecheck_convert_discards_qualifiers:ExtWarn>
t.c:16:13: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *' [-Wnon-literal-null-conversion]  <warn_non_literal_null_pointer:Warning>
t.c:19:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *' [-Wnon-literal-null-conversion]  <warn_non_literal_null_pointer:Warning>
t.c:20:6: warning: incompatible pointer types initializing 'int *' with an expression of type 'long *' [-Wincompatible-pointer-types]  <ext_typecheck_convert_incompatible_pointer:ExtWarn>
t.c:21:8: error: initializing 'double' with an expression of incompatible type 'int *'  <err_typecheck_convert_incompatible:Error>
t.c:24:8: warning: incompatible pointer types initializing 'void (*)(void)' with an expression of type 'int *' [-Wincompatible-pointer-types]  <ext_typecheck_convert_incompatible_pointer:ExtWarn>
t.c:25:13: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *' [-Wnon-literal-null-conversion]  <warn_non_literal_null_pointer:Warning>
t.c:26:11: warning: expression which evaluates to zero treated as a null pointer constant of type 'int *' [-Wnon-literal-null-conversion]  <warn_non_literal_null_pointer:Warning>
```
-pedantic: same.
-pedantic-errors makes errors of: `13:6 incompatible pointer types initializing 'int *' with an expression of type 'char *' [-Wincompatible-pointer-types]`; `14:6 initializing 'int *' with an expression of type 'const int *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]`; `15:7 initializing 'void *' with an expression of type 'const int *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]`; `20:6 incompatible pointer types initializing 'int *' with an expression of type 'long *' [-Wincompatible-pointer-types]`; `24:8 incompatible pointer types initializing 'void (*)(void)' with an expression of type 'int *' [-Wincompatible-pointer-types]`

#### 9.04 struct and union scalars, brace-enclosed scalars, empty initializer
```c
struct S { int m; } s0;
struct S s = 1;
int x = s0;
int y = {1};
int y2 = {1, 2};
int y3 = {{1}};
int y4 = {};
int *p9 = {0};
char *cp = {"x"};
_Complex double cd = {1, 2};
_Complex double cd2 = 1;
double d3 = {1.5, 2};
int y5 = {(1)};
int y6 = {1,};
int y7 = {{{1}}};
int y8 = {.m = 1};
int y9 = {[0] = 1};
```
```
t.c:2:10: error: initializing 'struct S' with an expression of incompatible type 'int'  <err_typecheck_convert_incompatible:Error>
t.c:3:5: error: initializing 'int' with an expression of incompatible type 'struct S'  <err_typecheck_convert_incompatible:Error>
t.c:5:14: warning: excess elements in scalar initializer [-Wexcess-initializers]  <ext_excess_initializers:ExtWarn>
t.c:6:11: warning: too many braces around scalar initializer [-Wmany-braces-around-scalar-init]  <ext_many_braces_around_init:ExtWarn>
t.c:12:19: warning: excess elements in scalar initializer [-Wexcess-initializers]  <ext_excess_initializers:ExtWarn>
t.c:15:11: warning: too many braces around scalar initializer [-Wmany-braces-around-scalar-init]  <ext_many_braces_around_init:ExtWarn>
t.c:15:12: warning: too many braces around scalar initializer [-Wmany-braces-around-scalar-init]  <ext_many_braces_around_init:ExtWarn>
t.c:16:5: error: initialization of non-aggregate type 'int' with a designated initializer list  <err_designated_init_for_non_aggregate:Error>
t.c:17:5: error: initialization of non-aggregate type 'int' with a designated initializer list  <err_designated_init_for_non_aggregate:Error>
```
-pedantic adds:
```
t.c:7:10: warning: use of an empty initializer is a C23 extension [-Wc23-extensions]  <ext_c_empty_initializer:Extension>
t.c:10:22: warning: complex initialization specifying real and imaginary components is an extension [-Wcomplex-component-init]  <ext_complex_component_init:Extension>
```
-pedantic-errors makes errors of: `5:14 excess elements in scalar initializer [-Wexcess-initializers]`; `6:11 too many braces around scalar initializer [-Wmany-braces-around-scalar-init]`; `7:10 use of an empty initializer is a C23 extension [-Wc23-extensions]`; `10:22 complex initialization specifying real and imaginary components is an extension [-Wcomplex-component-init]`; `12:19 excess elements in scalar initializer [-Wexcess-initializers]`; `15:11 too many braces around scalar initializer [-Wmany-braces-around-scalar-init]`; `15:12 too many braces around scalar initializer [-Wmany-braces-around-scalar-init]`
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 m 'int'
VarDecl col:21 used s0 'struct S'
VarDecl col:10 s 'struct S' cinit
VarDecl col:5 x 'int' cinit
VarDecl col:5 y 'int' cinit
VarDecl col:5 y2 'int' cinit
VarDecl col:5 y3 'int' cinit
VarDecl col:5 y4 'int' cinit
VarDecl col:6 p9 'int *' cinit
VarDecl col:7 cp 'char *' cinit
VarDecl col:17 cd '_Complex double' cinit
VarDecl col:17 cd2 '_Complex double' cinit
VarDecl col:8 d3 'double' cinit
VarDecl col:5 y5 'int' cinit
VarDecl col:5 y6 'int' cinit
VarDecl col:5 y7 'int' cinit
VarDecl col:5 y8 'int' cinit
VarDecl col:5 y9 'int' cinit
```

#### 9.05 initializers on things that cannot be initialized
```c
typedef int T = 1;
int fn(void) = 1;
struct I iv = {1};
struct I iw = 1;
int ia[] = 1;
int n;
extern int ea[];
int ib[] = {};
void v = 1;
int fa(void) = {1};
```
```
t.c:1:13: error: illegal initializer (only variables can be initialized)  <err_illegal_initializer:Error>
t.c:2:5: error: illegal initializer (only variables can be initialized)  <err_illegal_initializer:Error>
t.c:3:10: error: variable has incomplete type 'struct I'  <err_typecheck_decl_incomplete_type:Error>
t.c:3:8: note: forward declaration of 'struct I'  <note_forward_declaration:Note>
t.c:4:10: error: variable has incomplete type 'struct I'  <err_typecheck_decl_incomplete_type:Error>
t.c:3:8: note: forward declaration of 'struct I'  <note_forward_declaration:Note>
t.c:5:5: error: array initializer must be an initializer list or wide string literal  <err_array_init_not_init_list:Error>
t.c:9:6: error: variable has incomplete type 'void'  <err_typecheck_decl_incomplete_type:Error>
t.c:10:5: error: illegal initializer (only variables can be initialized)  <err_illegal_initializer:Error>
```
-pedantic adds:
```
t.c:8:12: warning: use of an empty initializer is a C23 extension [-Wc23-extensions]  <ext_c_empty_initializer:Extension>
t.c:8:12: warning: zero size arrays are an extension [-Wzero-length-array]  <ext_typecheck_zero_array_size:Extension>
```
-pedantic-errors makes errors of: `8:12 use of an empty initializer is a C23 extension [-Wc23-extensions]`; `8:12 zero size arrays are an extension [-Wzero-length-array]`

### 10. Array initializers and strings

#### 10.01 array size from the initializer; excess; designators; GNU ranges
```c
int n;
int a1[] = {1, 2, 3};
int a2[2] = {1, 2, 3};
int a3[] = {};
int a4[] = {[5] = 1};
int a5[3] = {[1] = 1, 2, 3};
int a6[3] = {[3] = 1};
int a7[3] = {[-1] = 1};
int a8[] = {[1 ... 3] = 5};
int a9[] = {[3 ... 1] = 5};
int a11[] = {[n] = 1};
int a12[] = {[1.0] = 1};
int a13[] = {[4] = 1, [1] = 2, 3};
int a14[] = {[2 ... 2] = 1};
int a15[4] = {[1 ... 5] = 1};
```
```
t.c:3:20: warning: excess elements in array initializer [-Wexcess-initializers]  <ext_excess_initializers:ExtWarn>
t.c:6:26: warning: excess elements in array initializer [-Wexcess-initializers]  <ext_excess_initializers:ExtWarn>
t.c:7:15: error: array designator index (3) exceeds array bounds (3)  <err_array_designator_too_large:Error>
t.c:8:15: error: array designator value '-1' is negative  <err_array_designator_negative:Error>
t.c:10:16: error: array designator range [3, 1] is empty  <err_array_designator_empty_range:Error>
t.c:11:15: error: expression is not an integer constant expression  <err_expr_not_ice:Error>
t.c:12:15: error: integer constant expression must have integer type, not 'double'  <err_ice_not_integral:Error>
t.c:15:22: error: array designator index (5) exceeds array bounds (4)  <err_array_designator_too_large:Error>
```
-pedantic adds:
```
t.c:4:12: warning: use of an empty initializer is a C23 extension [-Wc23-extensions]  <ext_c_empty_initializer:Extension>
t.c:4:12: warning: zero size arrays are an extension [-Wzero-length-array]  <ext_typecheck_zero_array_size:Extension>
t.c:9:16: warning: use of GNU array range extension [-Wgnu-designator]  <ext_gnu_array_range:Extension>
t.c:10:16: warning: use of GNU array range extension [-Wgnu-designator]  <ext_gnu_array_range:Extension>
t.c:14:17: warning: use of GNU array range extension [-Wgnu-designator]  <ext_gnu_array_range:Extension>
t.c:15:18: warning: use of GNU array range extension [-Wgnu-designator]  <ext_gnu_array_range:Extension>
```
-pedantic-errors makes errors of: `3:20 excess elements in array initializer [-Wexcess-initializers]`; `4:12 use of an empty initializer is a C23 extension [-Wc23-extensions]`; `4:12 zero size arrays are an extension [-Wzero-length-array]`; `6:26 excess elements in array initializer [-Wexcess-initializers]`; `9:16 use of GNU array range extension [-Wgnu-designator]`; `10:16 use of GNU array range extension [-Wgnu-designator]`; `14:17 use of GNU array range extension [-Wgnu-designator]`; `15:18 use of GNU array range extension [-Wgnu-designator]`
AST:
```
VarDecl col:5 used n 'int'
VarDecl col:5 a1 'int[3]' cinit
VarDecl col:5 a2 'int[2]' cinit
VarDecl col:5 a3 'int[0]' cinit
VarDecl col:5 a4 'int[6]' cinit
VarDecl col:5 a5 'int[3]' cinit
VarDecl col:5 a6 'int[3]' cinit
VarDecl col:5 a7 'int[3]'
VarDecl col:5 a8 'int[4]' cinit
VarDecl col:5 a9 'int[]'
VarDecl col:5 a11 'int[]'
VarDecl col:5 a12 'int[]'
VarDecl col:5 a13 'int[5]' cinit
VarDecl col:5 a14 'int[3]' cinit
VarDecl col:5 a15 'int[4]' cinit
```

#### 10.02 overriding initializers (-Winitializer-overrides)
```c
int a10[] = {[1] = 1, [1] = 2};
int a17[2] = {1, [0] = 2};
int a18[] = {[0 ... 3] = 1, [2] = 5};
int a19[3] = {[0] = 1, [0] = 1};
```
```
t.c:1:29: warning: initializer overrides prior initialization of this subobject [-Winitializer-overrides]  <warn_initializer_overrides:Warning>
t.c:1:20: note: previous initialization is here  <note_previous_initializer:Note>
t.c:2:24: warning: initializer overrides prior initialization of this subobject [-Winitializer-overrides]  <warn_initializer_overrides:Warning>
t.c:2:15: note: previous initialization is here  <note_previous_initializer:Note>
t.c:3:35: warning: initializer overrides prior initialization of this subobject [-Winitializer-overrides]  <warn_initializer_overrides:Warning>
t.c:3:26: note: previous initialization is here  <note_previous_initializer:Note>
t.c:4:30: warning: initializer overrides prior initialization of this subobject [-Winitializer-overrides]  <warn_initializer_overrides:Warning>
t.c:4:21: note: previous initialization is here  <note_previous_initializer:Note>
```
-pedantic adds:
```
t.c:3:17: warning: use of GNU array range extension [-Wgnu-designator]  <ext_gnu_array_range:Extension>
```
-pedantic-errors makes errors of: `3:17 use of GNU array range extension [-Wgnu-designator]`
`-Wno-initializer-overrides`:
```
(no diagnostics)
```

#### 10.03 multidimensional arrays: brace elision, missing braces
```c
int a14[2][2] = {1, 2, 3};
int a15[][2] = {1, 2, 3};
int a16[2][2] = {{1, 2, 3}};
int a17[2][2] = {{1}, 2, 3};
int a18[][3] = {{1}, [3] = {2}};
int a19[2][2] = {[1][1] = 4, [0] = {1}};
int a20[2][2] = {0};
int a21[2][2] = {{0}};
```
```
t.c:3:25: warning: excess elements in array initializer [-Wexcess-initializers]  <ext_excess_initializers:ExtWarn>
```
-pedantic: same.
-pedantic-errors makes errors of: `3:25 excess elements in array initializer [-Wexcess-initializers]`
`-Wmissing-braces`:
```
t.c:1:18: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{1:18-1:18}:"{"
      fix-it:{1:22-1:22}:"}"
t.c:1:24: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{1:24-1:24}:"{"
      fix-it:{1:25-1:25}:"}"
t.c:2:17: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{2:17-2:17}:"{"
      fix-it:{2:21-2:21}:"}"
t.c:2:23: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{2:23-2:23}:"{"
      fix-it:{2:24-2:24}:"}"
t.c:3:25: warning: excess elements in array initializer [-Wexcess-initializers]  <ext_excess_initializers:ExtWarn>
t.c:4:23: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{4:23-4:23}:"{"
      fix-it:{4:27-4:27}:"}"
```
`-Wall`:
```
t.c:1:18: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{1:18-1:18}:"{"
      fix-it:{1:22-1:22}:"}"
t.c:1:24: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{1:24-1:24}:"{"
      fix-it:{1:25-1:25}:"}"
t.c:2:17: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{2:17-2:17}:"{"
      fix-it:{2:21-2:21}:"}"
t.c:2:23: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{2:23-2:23}:"{"
      fix-it:{2:24-2:24}:"}"
t.c:3:25: warning: excess elements in array initializer [-Wexcess-initializers]  <ext_excess_initializers:ExtWarn>
t.c:4:23: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{4:23-4:23}:"{"
      fix-it:{4:27-4:27}:"}"
```
AST:
```
VarDecl col:5 a14 'int[2][2]' cinit
VarDecl col:5 a15 'int[2][2]' cinit
VarDecl col:5 a16 'int[2][2]' cinit
VarDecl col:5 a17 'int[2][2]' cinit
VarDecl col:5 a18 'int[4][3]' cinit
VarDecl col:5 a19 'int[2][2]' cinit
VarDecl col:5 a20 'int[2][2]' cinit
VarDecl col:5 a21 'int[2][2]' cinit
```

#### 10.04 character arrays from string literals: size, too long, exact fit, braces, signedness
```c
char s1[] = "abc";
char s2[3] = "abc";
char s3[2] = "abc";
char s4[] = {"abc"};
char s5[] = {"abc", "d"};
char s6[] = {{"abc"}};
unsigned char s7[] = "abc";
signed char s8[] = "abc";
char s9[4] = "ab";
char s10[2][4] = {"abc", "def"};
char s11[][4] = {"abc", "defg"};
char s12[][4] = {"abc", "defgh"};
char s13[] = ("abc");
char s14[] = {'a', 'b', 'c'};
char s15[3] = {"abc"};
char s16[1] = "";
char s17[0] = "";
const char s18[] = "x";
char s19[] = (char[]){"a"};
char s20[] = u8"ab";
char s21[2] = {"ab", };
```
```
t.c:3:14: warning: initializer-string for char array is too long [-Wexcess-initializers]  <ext_initializer_string_for_char_array_too_long:ExtWarn>
t.c:5:21: warning: excess elements in char array initializer [-Wexcess-initializers]  <ext_excess_initializers_in_char_array_initializer:ExtWarn>
t.c:6:15: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[4]' [-Wint-conversion]  <ext_typecheck_convert_pointer_int:ExtWarn+DefaultError>
t.c:6:14: warning: braces around scalar initializer [-Wbraced-scalar-init]  <warn_braces_around_init:Warning>
      fix-it:{6:14-6:15}:""
      fix-it:{6:20-6:21}:""
t.c:6:14: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:12:25: warning: initializer-string for char array is too long [-Wexcess-initializers]  <ext_initializer_string_for_char_array_too_long:ExtWarn>
```
-pedantic adds:
```
t.c:17:10: warning: zero size arrays are an extension [-Wzero-length-array]  <ext_typecheck_zero_array_size:Extension>
t.c:19:6: warning: initialization of an array of type 'char[]' from a compound literal of type 'char[2]' is a GNU extension [-Wgnu-compound-literal-initializer]  <ext_array_init_copy:Extension>
```
-pedantic-errors makes errors of: `3:14 initializer-string for char array is too long [-Wexcess-initializers]`; `5:21 excess elements in char array initializer [-Wexcess-initializers]`; `12:25 initializer-string for char array is too long [-Wexcess-initializers]`; `17:10 zero size arrays are an extension [-Wzero-length-array]`; `19:6 initialization of an array of type 'char[]' from a compound literal of type 'char[2]' is a GNU extension [-Wgnu-compound-literal-initializer]`
`-Wc++-compat`:
```
t.c:3:14: warning: initializer-string for char array is too long [-Wexcess-initializers]  <ext_initializer_string_for_char_array_too_long:ExtWarn>
t.c:5:21: warning: excess elements in char array initializer [-Wexcess-initializers]  <ext_excess_initializers_in_char_array_initializer:ExtWarn>
t.c:6:15: error: incompatible pointer to integer conversion initializing 'char' with an expression of type 'char[4]' [-Wint-conversion]  <ext_typecheck_convert_pointer_int:ExtWarn+DefaultError>
t.c:6:14: warning: braces around scalar initializer [-Wbraced-scalar-init]  <warn_braces_around_init:Warning>
      fix-it:{6:14-6:15}:""
      fix-it:{6:20-6:21}:""
t.c:6:14: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:12:25: warning: initializer-string for char array is too long [-Wexcess-initializers]  <ext_initializer_string_for_char_array_too_long:ExtWarn>
```
AST:
```
VarDecl col:6 s1 'char[4]' cinit
VarDecl col:6 s2 'char[3]' cinit
VarDecl col:6 s3 'char[2]' cinit
VarDecl col:6 s4 'char[4]' cinit
VarDecl col:6 s5 'char[4]' cinit
VarDecl col:6 s6 'char[1]' cinit
VarDecl col:15 s7 'unsigned char[4]' cinit
VarDecl col:13 s8 'signed char[4]' cinit
VarDecl col:6 s9 'char[4]' cinit
VarDecl col:6 s10 'char[2][4]' cinit
VarDecl col:6 s11 'char[2][4]' cinit
VarDecl col:6 s12 'char[2][4]' cinit
VarDecl col:6 s13 'char[4]' cinit
VarDecl col:6 s14 'char[3]' cinit
VarDecl col:6 s15 'char[3]' cinit
VarDecl col:6 s16 'char[1]' cinit
VarDecl col:6 s17 'char[0]' cinit
VarDecl col:12 s18 'const char[2]' cinit
VarDecl col:6 s19 'char[2]' cinit
VarDecl col:6 s20 'char[3]' cinit
VarDecl col:6 s21 'char[2]' cinit
```

#### 10.05 wide and unicode strings into arrays of wchar_t, char16_t, char32_t; mismatches
```c
__WCHAR_TYPE__ w1[] = L"ab";
char w2[] = L"ab";
__WCHAR_TYPE__ w3[] = "ab";
__WCHAR_TYPE__ w4[] = u"x";
unsigned short u16[] = u"ab";
unsigned int u32[] = U"ab";
__WCHAR_TYPE__ w5[] = U"ab";
int w6[] = L"ab";
unsigned int w7[] = L"ab";
long w8[] = L"ab";
short w9[] = u"ab";
int w10[] = U"ab";
unsigned short u17[] = U"ab";
__WCHAR_TYPE__ w11[2] = L"abc";
int ia[] = 1;
int ib[2] = "ab";
```
```
t.c:2:6: error: initializing char array with wide string literal  <err_array_init_wide_string_into_char:Error>
t.c:3:16: error: initializing wide char array with non-wide string literal  <err_array_init_narrow_string_into_wchar:Error>
t.c:4:16: error: initializing wide char array with incompatible wide string literal  <err_array_init_incompat_wide_string_into_wchar:Error>
t.c:7:16: error: initializing wide char array with incompatible wide string literal  <err_array_init_incompat_wide_string_into_wchar:Error>
t.c:9:14: error: initializing wide char array with incompatible wide string literal  <err_array_init_incompat_wide_string_into_wchar:Error>
t.c:10:6: error: array initializer must be an initializer list  <err_array_init_not_init_list:Error>
t.c:11:7: error: array initializer must be an initializer list  <err_array_init_not_init_list:Error>
t.c:12:5: error: initializing wide char array with incompatible wide string literal  <err_array_init_incompat_wide_string_into_wchar:Error>
t.c:13:16: error: initializing wide char array with incompatible wide string literal  <err_array_init_incompat_wide_string_into_wchar:Error>
t.c:14:25: warning: initializer-string for char array is too long [-Wexcess-initializers]  <ext_initializer_string_for_char_array_too_long:ExtWarn>
t.c:15:5: error: array initializer must be an initializer list or wide string literal  <err_array_init_not_init_list:Error>
t.c:16:5: error: initializing wide char array with non-wide string literal  <err_array_init_narrow_string_into_wchar:Error>
```
-pedantic: same.
-pedantic-errors makes errors of: `14:25 initializer-string for char array is too long [-Wexcess-initializers]`
`--target=aarch64-linux-gnu` differs from x86_64-linux-gnu:
```
- t.c:7:16: error: initializing wide char array with incompatible wide string literal  <err_array_init_incompat_wide_string_into_wchar:Error>
- t.c:9:14: error: initializing wide char array with incompatible wide string literal  <err_array_init_incompat_wide_string_into_wchar:Error>
- t.c:12:5: error: initializing wide char array with incompatible wide string literal  <err_array_init_incompat_wide_string_into_wchar:Error>
- t.c:15:5: error: array initializer must be an initializer list or wide string literal  <err_array_init_not_init_list:Error>
- t.c:16:5: error: initializing wide char array with non-wide string literal  <err_array_init_narrow_string_into_wchar:Error>
+ t.c:8:5: error: array initializer must be an initializer list  <err_array_init_not_init_list:Error>
+ t.c:12:5: error: array initializer must be an initializer list  <err_array_init_not_init_list:Error>
+ t.c:15:5: error: array initializer must be an initializer list  <err_array_init_not_init_list:Error>
+ t.c:16:5: error: array initializer must be an initializer list  <err_array_init_not_init_list:Error>
```
`--target=arm64-apple-macos`: same.
`--target=x86_64-apple-macos`: same.
AST:
```
VarDecl col:16 w1 'int[3]' cinit
VarDecl col:6 w2 'char[]' cinit
VarDecl col:16 w3 'int[]' cinit
VarDecl col:16 w4 'int[]' cinit
VarDecl col:16 u16 'unsigned short[3]' cinit
VarDecl col:14 u32 'unsigned int[3]' cinit
VarDecl col:16 w5 'int[]' cinit
VarDecl col:5 w6 'int[3]' cinit
VarDecl col:14 w7 'unsigned int[]' cinit
VarDecl col:6 w8 'long[]' cinit
VarDecl col:7 w9 'short[]' cinit
VarDecl col:5 w10 'int[]' cinit
VarDecl col:16 u17 'unsigned short[]' cinit
VarDecl col:16 w11 'int[2]' cinit
VarDecl col:5 ia 'int[]' cinit
VarDecl col:5 ib 'int[2]' cinit
```

#### 10.06 arrays from non-list initializers
```c
int a1[2] = {1, 2};
int a13[2] = a1;
char *ps[] = {"a", "b"};
int *pa[] = {a1, &a1[1], 0};
char s[4] = 0;
int z[] = {0}, zz[] = (int[]){0};
```
```
t.c:2:5: error: array initializer must be an initializer list or wide string literal  <err_array_init_not_init_list:Error>
t.c:5:6: error: array initializer must be an initializer list or string literal  <err_array_init_not_init_list:Error>
```
-pedantic adds:
```
t.c:6:16: warning: initialization of an array of type 'int[]' from a compound literal of type 'int[1]' is a GNU extension [-Wgnu-compound-literal-initializer]  <ext_array_init_copy:Extension>
```
-pedantic-errors makes errors of: `6:16 initialization of an array of type 'int[]' from a compound literal of type 'int[1]' is a GNU extension [-Wgnu-compound-literal-initializer]`

### 11. Structure and union initializers

#### 11.01 positional, designated, unknown fields, excess
```c
struct P { int x, y; };
struct P p1 = {1, 2};
struct P p2 = {.y = 2};
struct P p3 = {.z = 1};
struct P p4 = {1, 2, 3};
struct P p5 = {[0] = 1};
int arr[2] = {.x = 1};
struct P p6 = {.y = 1, 2};
struct P p7 = {.x = 1, .y = 2, };
struct P p8 = {.xx = 1};
struct P p9 = {.x.y = 1};
struct P p10 = {.y = 1, .x = 2};
struct P p11 = { y: 1 };
struct P p12 = {1, .x = 2};
```
```
t.c:4:17: error: field designator 'z' does not refer to any field in type 'struct P'  <err_field_designator_unknown:Error>
t.c:5:22: warning: excess elements in struct initializer [-Wexcess-initializers]  <ext_excess_initializers:ExtWarn>
t.c:6:16: error: array designator cannot initialize non-array type 'struct P'  <err_array_designator_non_array:Error>
t.c:7:15: error: field designator cannot initialize a non-struct, non-union type 'int[2]'  <err_field_designator_non_aggr:Error>
t.c:8:24: warning: excess elements in struct initializer [-Wexcess-initializers]  <ext_excess_initializers:ExtWarn>
t.c:10:17: error: field designator 'xx' does not refer to any field in type 'struct P'  <err_field_designator_unknown:Error>
t.c:11:18: error: field designator cannot initialize a non-struct, non-union type 'int'  <err_field_designator_non_aggr:Error>
t.c:13:18: warning: use of GNU old-style field designator extension [-Wgnu-designator]  <ext_gnu_old_style_field_designator:ExtWarn>
      fix-it:{13:18-13:20}:".y = "
t.c:14:25: warning: initializer overrides prior initialization of this subobject [-Winitializer-overrides]  <warn_initializer_overrides:Warning>
t.c:14:17: note: previous initialization is here  <note_previous_initializer:Note>
```
-pedantic: same.
-pedantic-errors makes errors of: `5:22 excess elements in struct initializer [-Wexcess-initializers]`; `8:24 excess elements in struct initializer [-Wexcess-initializers]`; `13:18 use of GNU old-style field designator extension [-Wgnu-designator]`
AST:
```
RecordDecl col:8 struct P definition
  FieldDecl col:16 x 'int'
  FieldDecl col:19 y 'int'
VarDecl col:10 p1 'struct P' cinit
VarDecl col:10 p2 'struct P' cinit
VarDecl col:10 p3 'struct P' cinit
VarDecl col:10 p4 'struct P' cinit
VarDecl col:10 p5 'struct P' cinit
VarDecl col:5 arr 'int[2]' cinit
VarDecl col:10 p6 'struct P' cinit
VarDecl col:10 p7 'struct P' cinit
VarDecl col:10 p8 'struct P' cinit
VarDecl col:10 p9 'struct P' cinit
VarDecl col:10 p10 'struct P' cinit
VarDecl col:10 p11 'struct P' cinit
VarDecl col:10 p12 'struct P' cinit
```

#### 11.02 nested records and arrays: designator chains, brace elision, overrides
```c
struct P { int x, y; };
struct Q { struct P p; int a[2]; };
struct Q q1 = {1, 2, 3, 4};
struct Q q2 = {.p.y = 1, .a[1] = 2};
struct Q q3 = {.p = {1, 2}, .p.x = 5};
struct Q q4 = {{1}, {2}};
struct Q q5 = {.p.x = 1, .p = {2}};
struct Q q6 = {{1, 2, 3}};
struct Q q7 = {.a = {1}, .a[1] = 2};
struct P ps[] = {[1].y = 3, [0] = {1, 2}};
struct P ps2[] = {1, 2, 3};
struct P ps3[2] = {{1, 2}, {3, 4}, {5, 6}};
```
```
t.c:5:36: warning: initializer overrides prior initialization of this subobject [-Winitializer-overrides]  <warn_initializer_overrides:Warning>
t.c:5:22: note: previous initialization is here  <note_previous_initializer:Note>
t.c:7:31: warning: initializer overrides prior initialization of this subobject [-Winitializer-overrides]  <warn_initializer_overrides:Warning>
t.c:7:18: note: previous initialization is here  <note_previous_initializer:Note>
t.c:8:23: warning: excess elements in struct initializer [-Wexcess-initializers]  <ext_excess_initializers:ExtWarn>
t.c:12:36: warning: excess elements in array initializer [-Wexcess-initializers]  <ext_excess_initializers:ExtWarn>
```
-pedantic: same.
-pedantic-errors makes errors of: `8:23 excess elements in struct initializer [-Wexcess-initializers]`; `12:36 excess elements in array initializer [-Wexcess-initializers]`
`-Wmissing-braces`:
```
t.c:3:16: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{3:16-3:16}:"{"
      fix-it:{3:20-3:20}:"}"
t.c:3:22: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{3:22-3:22}:"{"
      fix-it:{3:26-3:26}:"}"
t.c:5:36: warning: initializer overrides prior initialization of this subobject [-Winitializer-overrides]  <warn_initializer_overrides:Warning>
t.c:5:22: note: previous initialization is here  <note_previous_initializer:Note>
t.c:7:31: warning: initializer overrides prior initialization of this subobject [-Winitializer-overrides]  <warn_initializer_overrides:Warning>
t.c:7:18: note: previous initialization is here  <note_previous_initializer:Note>
t.c:8:23: warning: excess elements in struct initializer [-Wexcess-initializers]  <ext_excess_initializers:ExtWarn>
t.c:11:19: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{11:19-11:19}:"{"
      fix-it:{11:23-11:23}:"}"
t.c:11:25: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{11:25-11:25}:"{"
      fix-it:{11:26-11:26}:"}"
t.c:12:36: warning: excess elements in array initializer [-Wexcess-initializers]  <ext_excess_initializers:ExtWarn>
```
AST:
```
RecordDecl col:8 struct P definition
  FieldDecl col:16 x 'int'
  FieldDecl col:19 y 'int'
RecordDecl col:8 struct Q definition
  FieldDecl col:21 p 'struct P'
  FieldDecl col:28 a 'int[2]'
VarDecl col:10 q1 'struct Q' cinit
VarDecl col:10 q2 'struct Q' cinit
VarDecl col:10 q3 'struct Q' cinit
VarDecl col:10 q4 'struct Q' cinit
VarDecl col:10 q5 'struct Q' cinit
VarDecl col:10 q6 'struct Q' cinit
VarDecl col:10 q7 'struct Q' cinit
VarDecl col:10 ps 'struct P[2]' cinit
VarDecl col:10 ps2 'struct P[2]' cinit
VarDecl col:10 ps3 'struct P[2]' cinit
```

#### 11.03 unions: first member, designated, excess, overrides
```c
union U { int i; float f; char c[4]; };
union U u1 = {1.5};
union U u2 = {.f = 1.5};
union U u3 = {1, 2};
union U u4 = {.i = 1, .f = 2};
union U u5 = {.c = "abc"};
union U u6 = {.c[2] = 1};
union U u7 = {};
union U u8 = {{1}};
union U u9 = {.f = 1, .f = 2};
union V { struct { int a, b; } s; int i; } v1 = {.s.a = 1, .s.b = 2};
union V v2 = {.s.a = 1, .i = 2};
```
```
t.c:2:15: warning: implicit conversion from 'double' to 'int' changes value from 1.5 to 1 [-Wliteral-conversion]  <warn_impcast_literal_float_to_integer:Warning>
t.c:4:18: warning: excess elements in union initializer [-Wexcess-initializers]  <ext_excess_initializers:ExtWarn>
t.c:5:23: warning: initializer overrides prior initialization of this subobject [-Winitializer-overrides]  <warn_initializer_overrides:Warning>
t.c:5:20: note: previous initialization is here  <note_previous_initializer:Note>
t.c:9:15: warning: braces around scalar initializer [-Wbraced-scalar-init]  <warn_braces_around_init:Warning>
      fix-it:{9:15-9:16}:""
      fix-it:{9:17-9:18}:""
t.c:10:28: warning: initializer overrides prior initialization of this subobject [-Winitializer-overrides]  <warn_initializer_overrides:Warning>
t.c:10:20: note: previous initialization is here  <note_previous_initializer:Note>
t.c:12:25: warning: initializer overrides prior initialization of this subobject [-Winitializer-overrides]  <warn_initializer_overrides:Warning>
t.c:12:17: note: previous initialization is here  <note_previous_initializer:Note>
```
-pedantic adds:
```
t.c:8:14: warning: use of an empty initializer is a C23 extension [-Wc23-extensions]  <ext_c_empty_initializer:Extension>
```
-pedantic-errors makes errors of: `4:18 excess elements in union initializer [-Wexcess-initializers]`; `8:14 use of an empty initializer is a C23 extension [-Wc23-extensions]`
AST:
```
RecordDecl col:7 union U definition
  FieldDecl col:15 i 'int'
  FieldDecl col:24 f 'float'
  FieldDecl col:32 c 'char[4]'
VarDecl col:9 u1 'union U' cinit
VarDecl col:9 u2 'union U' cinit
VarDecl col:9 u3 'union U' cinit
VarDecl col:9 u4 'union U' cinit
VarDecl col:9 u5 'union U' cinit
VarDecl col:9 u6 'union U' cinit
VarDecl col:9 u7 'union U' cinit
VarDecl col:9 u8 'union U' cinit
VarDecl col:9 u9 'union U' cinit
RecordDecl col:7 union V definition
  RecordDecl col:11 struct definition
  FieldDecl col:32 s 'struct (unnamed struct at t.c:11:11)':'struct V::(unnamed at t.c:11:11)'
  FieldDecl col:39 i 'int'
VarDecl col:44 v1 'union V' cinit
VarDecl col:9 v2 'union V' cinit
```

#### 11.04 flexible array members, anonymous members, bit-fields, char arrays in structs
```c
struct F { int n; int d[]; };
struct F f1 = {1, {2, 3}};
struct F f2 = {1};
struct F f3 = {.d = {1}};
struct F f4 = {1, 2, 3};
struct F f5[2] = {{1, {2}}};
struct F f6 = {1, {}};
struct F f7 = {.n = 1, .d[2] = 5};
struct A { int x; struct { int y; }; union { int z; float w; }; } a1 = {1, 2, 3};
struct A a2 = {.y = 2, .w = 1.0f};
struct B { int a : 3; unsigned b : 1; int c : 1; } b1 = {4, 2, 1};
struct N { char name[4]; int k; } n1 = {"abcd", 1};
struct N n2 = {"abcde", 1};
struct N n3 = {'a', 'b', 'c', 'd', 5};
struct N n4 = {{"ab"}, 1};
struct G { struct F f; } g1 = {{1, {2}}};
```
```
t.c:6:23: error: initialization of flexible array member is not allowed  <err_flexible_array_init:Error>
t.c:1:23: note: initialized flexible array member 'd' is here  <note_flexible_array_member:Note>
t.c:8:26: error: designator into flexible array member subobject  <err_designator_into_flexible_array_member:Error>
t.c:1:23: note: initialized flexible array member 'd' is here  <note_flexible_array_member:Note>
t.c:8:32: error: flexible array requires brace-enclosed initializer  <err_flexible_array_init_needs_braces:Error>
t.c:1:23: note: initialized flexible array member 'd' is here  <note_flexible_array_member:Note>
t.c:11:58: warning: implicit truncation from 'int' to bit-field changes value from 4 to -4 [-Wbitfield-constant-conversion]  <warn_impcast_bitfield_precision_constant:Warning>
t.c:11:61: warning: implicit truncation from 'int' to bit-field changes value from 2 to 0 [-Wbitfield-constant-conversion]  <warn_impcast_bitfield_precision_constant:Warning>
t.c:11:64: warning: implicit truncation from 'int' to a one-bit wide bit-field changes value from 1 to -1 [-Wsingle-bit-bitfield-constant-conversion]  <warn_impcast_single_bit_bitield_precision_constant:Warning>
t.c:13:16: warning: initializer-string for char array is too long [-Wexcess-initializers]  <ext_initializer_string_for_char_array_too_long:ExtWarn>
t.c:16:36: error: initialization of flexible array member is not allowed  <err_flexible_array_init:Error>
t.c:1:23: note: initialized flexible array member 'd' is here  <note_flexible_array_member:Note>
```
-pedantic adds:
```
t.c:2:19: warning: flexible array initialization is a GNU extension [-Wgnu-flexible-array-initializer]  <ext_flexible_array_init:Extension>
t.c:4:21: warning: flexible array initialization is a GNU extension [-Wgnu-flexible-array-initializer]  <ext_flexible_array_init:Extension>
t.c:5:19: warning: flexible array initialization is a GNU extension [-Wgnu-flexible-array-initializer]  <ext_flexible_array_init:Extension>
t.c:6:12: warning: 'struct F' may not be used as an array element due to flexible array member [-Wflexible-array-extensions]  <ext_flexible_array_in_array:Extension>
t.c:7:19: warning: use of an empty initializer is a C23 extension [-Wc23-extensions]  <ext_c_empty_initializer:Extension>
t.c:7:19: warning: flexible array initialization is a GNU extension [-Wgnu-flexible-array-initializer]  <ext_flexible_array_init:Extension>
t.c:7:19: warning: zero size arrays are an extension [-Wzero-length-array]  <ext_typecheck_zero_array_size:Extension>
t.c:16:21: warning: 'f' may not be nested in a struct due to flexible array member [-Wflexible-array-extensions]  <ext_flexible_array_in_struct:Extension>
```
-pedantic-errors makes errors of: `2:19 flexible array initialization is a GNU extension [-Wgnu-flexible-array-initializer]`; `4:21 flexible array initialization is a GNU extension [-Wgnu-flexible-array-initializer]`; `5:19 flexible array initialization is a GNU extension [-Wgnu-flexible-array-initializer]`; `6:12 'struct F' may not be used as an array element due to flexible array member [-Wflexible-array-extensions]`; `7:19 use of an empty initializer is a C23 extension [-Wc23-extensions]`; `7:19 flexible array initialization is a GNU extension [-Wgnu-flexible-array-initializer]`; `7:19 zero size arrays are an extension [-Wzero-length-array]`; `13:16 initializer-string for char array is too long [-Wexcess-initializers]`; `16:21 'f' may not be nested in a struct due to flexible array member [-Wflexible-array-extensions]`
`-Wall -Wextra`:
```
t.c:5:19: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{5:19-5:19}:"{"
      fix-it:{5:23-5:23}:"}"
t.c:6:23: error: initialization of flexible array member is not allowed  <err_flexible_array_init:Error>
t.c:1:23: note: initialized flexible array member 'd' is here  <note_flexible_array_member:Note>
t.c:8:26: error: designator into flexible array member subobject  <err_designator_into_flexible_array_member:Error>
t.c:1:23: note: initialized flexible array member 'd' is here  <note_flexible_array_member:Note>
t.c:8:32: error: flexible array requires brace-enclosed initializer  <err_flexible_array_init_needs_braces:Error>
t.c:1:23: note: initialized flexible array member 'd' is here  <note_flexible_array_member:Note>
t.c:9:76: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{9:76-9:76}:"{"
      fix-it:{9:77-9:77}:"}"
t.c:9:79: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{9:79-9:79}:"{"
      fix-it:{9:80-9:80}:"}"
t.c:11:58: warning: implicit truncation from 'int' to bit-field changes value from 4 to -4 [-Wbitfield-constant-conversion]  <warn_impcast_bitfield_precision_constant:Warning>
t.c:11:61: warning: implicit truncation from 'int' to bit-field changes value from 2 to 0 [-Wbitfield-constant-conversion]  <warn_impcast_bitfield_precision_constant:Warning>
t.c:11:64: warning: implicit truncation from 'int' to a one-bit wide bit-field changes value from 1 to -1 [-Wsingle-bit-bitfield-constant-conversion]  <warn_impcast_single_bit_bitield_precision_constant:Warning>
t.c:13:16: warning: initializer-string for char array is too long [-Wexcess-initializers]  <ext_initializer_string_for_char_array_too_long:ExtWarn>
t.c:14:16: warning: suggest braces around initialization of subobject [-Wmissing-braces]  <warn_missing_braces:Warning+DefaultIgnore>
      fix-it:{14:16-14:16}:"{"
      fix-it:{14:34-14:34}:"}"
t.c:16:36: error: initialization of flexible array member is not allowed  <err_flexible_array_init:Error>
t.c:1:23: note: initialized flexible array member 'd' is here  <note_flexible_array_member:Note>
```
AST:
```
RecordDecl col:8 struct F definition
  FieldDecl col:16 n 'int'
  FieldDecl col:23 d 'int[]'
VarDecl col:10 f1 'struct F' cinit
VarDecl col:10 f2 'struct F' cinit
VarDecl col:10 f3 'struct F' cinit
VarDecl col:10 f4 'struct F' cinit
VarDecl col:10 f5 'struct F[2]' cinit
VarDecl col:10 f6 'struct F' cinit
VarDecl col:10 f7 'struct F' cinit
RecordDecl col:8 struct A definition
  FieldDecl col:16 x 'int'
  RecordDecl col:19 struct definition
  FieldDecl col:19 implicit 'struct A::(anonymous at t.c:9:19)'
  IndirectFieldDecl col:32 implicit y 'int'
  RecordDecl col:38 union definition
  FieldDecl col:38 implicit 'union A::(anonymous at t.c:9:38)'
  IndirectFieldDecl col:50 implicit z 'int'
  IndirectFieldDecl col:59 implicit w 'float'
VarDecl col:67 a1 'struct A' cinit
VarDecl col:10 a2 'struct A' cinit
RecordDecl col:8 struct B definition
  FieldDecl col:16 a 'int'
  FieldDecl col:32 b 'unsigned int'
  FieldDecl col:43 c 'int'
VarDecl col:52 b1 'struct B' cinit
RecordDecl col:8 struct N definition
  FieldDecl col:17 name 'char[4]'
  FieldDecl col:30 k 'int'
VarDecl col:35 n1 'struct N' cinit
VarDecl col:10 n2 'struct N' cinit
VarDecl col:10 n3 'struct N' cinit
VarDecl col:10 n4 'struct N' cinit
RecordDecl col:8 struct G definition
  FieldDecl col:21 f 'struct F'
VarDecl col:26 g1 'struct G' cinit
```

#### 11.05 records from expressions; empty, zero, C89 designators
```c
struct S { int a; int b; } s0;
const struct S cs = {1, 2};
struct S s1 = {};
struct S s2 = {0};
struct S s3 = 0;
struct S s4 = s0;
struct S s5 = cs;
struct S s6 = {s0.a};
struct S s7 = {.a = 1};
```
```
t.c:5:10: error: initializing 'struct S' with an expression of incompatible type 'int'  <err_typecheck_convert_incompatible:Error>
t.c:6:15: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:8:19: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
```
-pedantic adds:
```
t.c:3:15: warning: use of an empty initializer is a C23 extension [-Wc23-extensions]  <ext_c_empty_initializer:Extension>
```
-pedantic-errors makes errors of: `3:15 use of an empty initializer is a C23 extension [-Wc23-extensions]`
`-std=c89 -pedantic`:
```
t.c:3:15: warning: use of an empty initializer is a C23 extension [-Wc23-extensions]  <ext_c_empty_initializer:Extension>
t.c:5:10: error: initializing 'struct S' with an expression of incompatible type 'int'  <err_typecheck_convert_incompatible:Error>
t.c:6:15: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:8:19: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:9:16: warning: designated initializers are a C99 feature [-Wc99-designator]  <ext_designated_init:Extension>
```
`-Wmissing-field-initializers`:
```
t.c:5:10: error: initializing 'struct S' with an expression of incompatible type 'int'  <err_typecheck_convert_incompatible:Error>
t.c:6:15: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:8:20: warning: missing field 'b' initializer [-Wmissing-field-initializers]  <warn_missing_field_initializers:Warning+DefaultIgnore>
t.c:8:19: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
```

### 12. Static storage: constant initializers and address constants

#### 12.01 address constants that are accepted
```c
int g; int arr[10]; struct S { int a; int b[3]; } s; void f(void); static int sg; extern int eg;
int *a1 = &g;
int *a2 = &arr[3];
int *a3 = arr + 3;
int *a4 = &s.b[1];
char *a5 = (char *)&g + 4;
char *a6 = "abc" + 1;
void (*a7)(void) = f;
void (*a8)(void) = &f;
long a9 = (long)&g;
long a13 = (long)&g + 1;
int *a16 = &arr[10];
int *a21 = &(int){1};
int *a22 = (int *)0;
int *a23 = (int *)4096;
int *a32 = &*&g;
int **a33 = &a1;
int *a37 = &sg;
int *a38 = &eg;
int (*a40)[10] = &arr;
int *a41 = arr;
long a43 = (long)f;
int *a44 = (int *)&s + 1;
unsigned long a45 = (unsigned long)&((struct S *)0)->b[1];
int *a46 = &((struct S *)0)->b[1];
int *a47 = arr - 1 + 2;
char *a48 = &"abc"[1];
int *a49 = &arr[1] - 1;
void *a50 = &f;
int *a51 = 1 ? &g : 0;
const char *a52 = __func__;
```
```
t.c:7:18: warning: adding 'int' to a string does not append to the string [-Wstring-plus-int]  <warn_string_plus_int:Warning>
t.c:7:18: note: use array indexing to silence this warning  <note_string_plus_scalar_silence:Note>
      fix-it:{7:12-7:12}:"&"
      fix-it:{7:18-7:19}:"["
      fix-it:{7:21-7:21}:"]"
t.c:31:19: warning: predefined identifier is only valid inside function [-Wpredefined-identifier-outside-function]  <ext_predef_outside_function:Warning>
```
-pedantic adds:
```
t.c:29:7: warning: initializing 'void *' with an expression of type 'void (*)(void)' converts between void pointer and function pointer [-Wpedantic]  <ext_typecheck_convert_pointer_void_func:Extension>
```
-pedantic-errors makes errors of: `29:7 initializing 'void *' with an expression of type 'void (*)(void)' converts between void pointer and function pointer [-Wpedantic]`
AST:
```
VarDecl col:5 used g 'int'
VarDecl col:12 used arr 'int[10]'
RecordDecl col:28 struct S definition
  FieldDecl col:36 a 'int'
  FieldDecl col:43 referenced b 'int[3]'
VarDecl col:51 used s 'struct S'
FunctionDecl col:59 used f 'void (void)'
VarDecl col:79 used sg 'int' static
VarDecl col:94 used eg 'int' extern
VarDecl col:6 used a1 'int *' cinit
  UnaryOperator 'int *' prefix '&' cannot overflow
    DeclRefExpr 'int' lvalue Var 'g' 'int'
VarDecl col:6 a2 'int *' cinit
  UnaryOperator 'int *' prefix '&' cannot overflow
    ArraySubscriptExpr 'int' lvalue
      ImplicitCastExpr 'int *' <ArrayToPointerDecay>
        DeclRefExpr 'int[10]' lvalue Var 'arr' 'int[10]'
      IntegerLiteral 'int' 3
VarDecl col:6 a3 'int *' cinit
  BinaryOperator 'int *' '+'
    ImplicitCastExpr 'int *' <ArrayToPointerDecay>
      DeclRefExpr 'int[10]' lvalue Var 'arr' 'int[10]'
    IntegerLiteral 'int' 3
VarDecl col:6 a4 'int *' cinit
  UnaryOperator 'int *' prefix '&' cannot overflow
    ArraySubscriptExpr 'int' lvalue
      ImplicitCastExpr 'int *' <ArrayToPointerDecay>
        MemberExpr 'int[3]' lvalue .b
          DeclRefExpr 'struct S' lvalue Var 's' 'struct S'
      IntegerLiteral 'int' 1
VarDecl col:7 a5 'char *' cinit
  BinaryOperator 'char *' '+'
    CStyleCastExpr 'char *' <BitCast>
      UnaryOperator 'int *' prefix '&' cannot overflow
        DeclRefExpr 'int' lvalue Var 'g' 'int'
    IntegerLiteral 'int' 4
VarDecl col:7 a6 'char *' cinit
  BinaryOperator 'char *' '+'
    ImplicitCastExpr 'char *' <ArrayToPointerDecay>
      StringLiteral 'char[4]' lvalue "abc"
    IntegerLiteral 'int' 1
VarDecl col:8 a7 'void (*)(void)' cinit
  ImplicitCastExpr 'void (*)(void)' <FunctionToPointerDecay>
    DeclRefExpr 'void (void)' Function 'f' 'void (void)'
VarDecl col:8 a8 'void (*)(void)' cinit
  UnaryOperator 'void (*)(void)' prefix '&' cannot overflow
    DeclRefExpr 'void (void)' Function 'f' 'void (void)'
VarDecl col:6 a9 'long' cinit
  CStyleCastExpr 'long' <PointerToIntegral>
    UnaryOperator 'int *' prefix '&' cannot overflow
      DeclRefExpr 'int' lvalue Var 'g' 'int'
VarDecl col:6 a13 'long' cinit
  BinaryOperator 'long' '+'
    CStyleCastExpr 'long' <PointerToIntegral>
      UnaryOperator 'int *' prefix '&' cannot overflow
        DeclRefExpr 'int' lvalue Var 'g' 'int'
    ImplicitCastExpr 'long' <IntegralCast>
      IntegerLiteral 'int' 1
VarDecl col:6 a16 'int *' cinit
  UnaryOperator 'int *' prefix '&' cannot overflow
    ArraySubscriptExpr 'int' lvalue
      ImplicitCastExpr 'int *' <ArrayToPointerDecay>
        DeclRefExpr 'int[10]' lvalue Var 'arr' 'int[10]'
      IntegerLiteral 'int' 10
VarDecl col:6 a21 'int *' cinit
  UnaryOperator 'int *' prefix '&' cannot overflow
    CompoundLiteralExpr 'int' lvalue
      InitListExpr 'int'
        ConstantExpr 'int'
          IntegerLiteral 'int' 1
VarDecl col:6 a22 'int *' cinit
  CStyleCastExpr 'int *' <NullToPointer>
    IntegerLiteral 'int' 0
VarDecl col:6 a23 'int *' cinit
  CStyleCastExpr 'int *' <IntegralToPointer>
    IntegerLiteral 'int' 4096
VarDecl col:6 a32 'int *' cinit
  UnaryOperator 'int *' prefix '&' cannot overflow
    UnaryOperator 'int' lvalue prefix '*' cannot overflow
      UnaryOperator 'int *' prefix '&' cannot overflow
        DeclRefExpr 'int' lvalue Var 'g' 'int'
VarDecl col:7 a33 'int **' cinit
  UnaryOperator 'int **' prefix '&' cannot overflow
    DeclRefExpr 'int *' lvalue Var 'a1' 'int *'
VarDecl col:6 a37 'int *' cinit
  UnaryOperator 'int *' prefix '&' cannot overflow
    DeclRefExpr 'int' lvalue Var 'sg' 'int'
VarDecl col:6 a38 'int *' cinit
  UnaryOperator 'int *' prefix '&' cannot overflow
    DeclRefExpr 'int' lvalue Var 'eg' 'int'
VarDecl col:7 a40 'int (*)[10]' cinit
  UnaryOperator 'int (*)[10]' prefix '&' cannot overflow
    DeclRefExpr 'int[10]' lvalue Var 'arr' 'int[10]'
VarDecl col:6 a41 'int *' cinit
  ImplicitCastExpr 'int *' <ArrayToPointerDecay>
    DeclRefExpr 'int[10]' lvalue Var 'arr' 'int[10]'
VarDecl col:6 a43 'long' cinit
  CStyleCastExpr 'long' <PointerToIntegral>
    ImplicitCastExpr 'void (*)(void)' <FunctionToPointerDecay> part_of_explicit_cast
      DeclRefExpr 'void (void)' Function 'f' 'void (void)'
VarDecl col:6 a44 'int *' cinit
  BinaryOperator 'int *' '+'
    CStyleCastExpr 'int *' <BitCast>
      UnaryOperator 'struct S *' prefix '&' cannot overflow
        DeclRefExpr 'struct S' lvalue Var 's' 'struct S'
    IntegerLiteral 'int' 1
VarDecl col:15 a45 'unsigned long' cinit
  CStyleCastExpr 'unsigned long' <PointerToIntegral>
    UnaryOperator 'int *' prefix '&' cannot overflow
      ArraySubscriptExpr 'int' lvalue
        ImplicitCastExpr 'int *' <ArrayToPointerDecay>
          MemberExpr 'int[3]' lvalue ->b
            ParenExpr 'struct S *'
              CStyleCastExpr 'struct S *' <NullToPointer>
                IntegerLiteral 'int' 0
        IntegerLiteral 'int' 1
VarDecl col:6 a46 'int *' cinit
  UnaryOperator 'int *' prefix '&' cannot overflow
    ArraySubscriptExpr 'int' lvalue
      ImplicitCastExpr 'int *' <ArrayToPointerDecay>
        MemberExpr 'int[3]' lvalue ->b
          ParenExpr 'struct S *'
            CStyleCastExpr 'struct S *' <NullToPointer>
              IntegerLiteral 'int' 0
      IntegerLiteral 'int' 1
VarDecl col:6 a47 'int *' cinit
  BinaryOperator 'int *' '+'
    BinaryOperator 'int *' '-'
      ImplicitCastExpr 'int *' <ArrayToPointerDecay>
        DeclRefExpr 'int[10]' lvalue Var 'arr' 'int[10]'
      IntegerLiteral 'int' 1
    IntegerLiteral 'int' 2
VarDecl col:7 a48 'char *' cinit
  UnaryOperator 'char *' prefix '&' cannot overflow
    ArraySubscriptExpr 'char' lvalue
      ImplicitCastExpr 'char *' <ArrayToPointerDecay>
        StringLiteral 'char[4]' lvalue "abc"
      IntegerLiteral 'int' 1
VarDecl col:6 a49 'int *' cinit
  BinaryOperator 'int *' '-'
    UnaryOperator 'int *' prefix '&' cannot overflow
      ArraySubscriptExpr 'int' lvalue
        ImplicitCastExpr 'int *' <ArrayToPointerDecay>
          DeclRefExpr 'int[10]' lvalue Var 'arr' 'int[10]'
        IntegerLiteral 'int' 1
    IntegerLiteral 'int' 1
VarDecl col:7 a50 'void *' cinit
  ImplicitCastExpr 'void *' <BitCast>
    UnaryOperator 'void (*)(void)' prefix '&' cannot overflow
      DeclRefExpr 'void (void)' Function 'f' 'void (void)'
VarDecl col:6 a51 'int *' cinit
  ConditionalOperator 'int *'
    IntegerLiteral 'int' 1
    UnaryOperator 'int *' prefix '&' cannot overflow
      DeclRefExpr 'int' lvalue Var 'g' 'int'
    ImplicitCastExpr 'int *' <NullToPointer>
      IntegerLiteral 'int' 0
VarDecl col:13 a52 'const char *' cinit
  ImplicitCastExpr 'const char *' <ArrayToPointerDecay>
    PredefinedExpr 'const char[1]' lvalue __func__
      StringLiteral 'const char[1]' lvalue ""
```

#### 12.02 non-constant initializers: the culprit's location
```c
int g; int arr[10]; struct S { int a; int b[3]; } s; _Thread_local int tg; const int k = 5;
int a18 = g;
int a19 = 1 + g * 2;
int a20[] = {1, g};
struct S s2 = {1, {2, g}};
long a14 = (long)&g * 2;
int a29 = k;
int a30 = *&g;
int a31 = arr[1];
int *a39 = &tg;
int a42 = s.a;
long a15 = &arr[3] - &arr[1];
long a53 = &g - &g;
double a24 = (double)(long)&g;
int a54 = (1, g);
int a55 = 0 && g;
int a56 = 1 || g;
int a57 = 0 ? g : 1;
int a58 = sizeof(g) + 1;
struct S s3 = s;
int *a59 = &arr[g];
int a60 = g ? 1 : 2;
```
```
t.c:2:11: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:3:13: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:4:17: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:5:23: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:6:21: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:8:11: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:9:11: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:10:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:11:13: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:14:14: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:15:12: warning: left operand of comma operator has no effect [-Wunused-value]  <warn_unused_comma_left_operand:Warning>
t.c:15:13: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:20:15: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:21:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:22:11: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
```
-pedantic: same.

#### 12.03 comparisons and arithmetic on addresses in static initializers
```c
int g, h; int arr[10]; void f(void);
int a34 = &g == &g;
int a35 = &g == 0;
int a36 = &g != &h;
int a61 = &arr[1] < &arr[2];
int a42 = f == 0;
int a62 = !&g;
long a63 = (long)&g == 0;
int a64 = &g ? 1 : 2;
long a65 = (long)&arr[4] - (long)&arr[0];
long a66 = (char *)&arr[4] - (char *)arr;
_Bool a67 = &g;
int a68 = (int)(_Bool)&g;
```
```
t.c:3:12: warning: comparison of address of 'g' equal to a null pointer is always false [-Wtautological-pointer-compare]  <warn_null_pointer_compare:Warning>
t.c:6:11: warning: comparison of function 'f' equal to a null pointer is always false [-Wtautological-pointer-compare]  <warn_null_pointer_compare:Warning>
t.c:6:11: note: prefix with the address-of operator to silence this warning  <note_function_warning_silence:Note>
      fix-it:{6:11-6:11}:"&"
t.c:7:13: warning: address of 'g' will always evaluate to 'true' [-Wpointer-bool-conversion]  <warn_impcast_pointer_to_bool:Warning>
t.c:8:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:9:12: warning: address of 'g' will always evaluate to 'true' [-Wpointer-bool-conversion]  <warn_impcast_pointer_to_bool:Warning>
t.c:10:26: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:12:14: warning: address of 'g' will always evaluate to 'true' [-Wpointer-bool-conversion]  <warn_impcast_pointer_to_bool:Warning>
```
-pedantic: same.

#### 12.04 arithmetic constant expressions: floating values, casts
```c
double d1 = 1.0 / 3;
float f1 = 1.0f + 1;
int i1 = (int)2.5;
int i2 = 2.5 > 1;
double d2 = (double)(1 << 3);
_Complex double c1 = 1.0;
_Complex float c2 = 1.0 + 2.0;
double d3 = 1.0 / 0.0;
double d4 = 0.0 / 0.0;
int i3 = (int)(1.0 / 0.0);
int i4 = 1 / 0;
long double ld = 1.0L / 3;
```
```
t.c:11:12: warning: division by zero is undefined [-Wdivision-by-zero]  <warn_remainder_division_by_zero:Warning>
t.c:11:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
```
-pedantic: same.

#### 12.05 extern with initializer, tentative definitions with initializers
```c
int t; int t = 1; int t;
extern int e = 1;
static int st; static int st = 2;
int u = 1; int u;
extern int v; int v = 3;
```
```
t.c:2:12: warning: 'extern' variable has an initializer [-Wextern-initializer]  <warn_extern_init:Warning>
```
-pedantic: same.

### 13. GNU folding beyond integer constant expressions

#### 13.01 offsetof idioms: macro form vs __builtin_offsetof in each ICE context
```c
struct S { int a; int m[4]; };
int a1[(unsigned long)&((struct S *)0)->m[2]];
int a2[__builtin_offsetof(struct S, m[2])];
enum { E1 = (unsigned long)&((struct S *)0)->m[2], E2 = __builtin_offsetof(struct S, m[2]) };
enum { E3 = (char *)&((struct S *)0)->m[2] - (char *)0 };
enum { E4 = (unsigned long)&((struct S *)0)->m[2] - (unsigned long)&((struct S *)0)->m[0] };
int a3[(int)(long)&((struct S *)0)->m];
int a4[1 + (unsigned long)&((struct S *)0)->m];
unsigned long a5 = (unsigned long)&((struct S *)0)->m[2];
int a6 = (int)(unsigned long)&((struct S *)0)->m[2];
char a7 = (char)(unsigned long)&((struct S *)0)->m[2];
```
```
t.c:2:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]  <ext_vla_folded_to_constant:ExtWarn>
t.c:7:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]  <ext_vla_folded_to_constant:ExtWarn>
t.c:8:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]  <ext_vla_folded_to_constant:ExtWarn>
```
-pedantic adds:
```
t.c:4:13: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]  <ext_expr_not_ice:Extension>
t.c:4:13: note: this conversion is not allowed in a constant expression  <note_constexpr_invalid_cast:Note>
t.c:5:13: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]  <ext_expr_not_ice:Extension>
t.c:5:13: note: this conversion is not allowed in a constant expression  <note_constexpr_invalid_cast:Note>
t.c:6:13: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]  <ext_expr_not_ice:Extension>
t.c:6:13: note: this conversion is not allowed in a constant expression  <note_constexpr_invalid_cast:Note>
```
-pedantic-errors makes errors of: `2:5 variable length array folded to constant array as an extension [-Wgnu-folding-constant]`; `4:13 expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`; `5:13 expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`; `6:13 expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`; `7:5 variable length array folded to constant array as an extension [-Wgnu-folding-constant]`; `8:5 variable length array folded to constant array as an extension [-Wgnu-folding-constant]`
AST:
```
RecordDecl col:8 struct S definition
  FieldDecl col:16 a 'int'
  FieldDecl col:23 referenced m 'int[4]'
VarDecl col:5 a1 'int[12]'
VarDecl col:5 a2 'int[12]'
EnumDecl col:1
  EnumConstantDecl col:8 E1 'int'
  EnumConstantDecl col:52 E2 'int'
EnumDecl col:1
  EnumConstantDecl col:8 E3 'int'
EnumDecl col:1
  EnumConstantDecl col:8 E4 'int'
VarDecl col:5 a3 'int[4]'
VarDecl col:5 a4 'int[5]'
VarDecl col:15 a5 'unsigned long' cinit
VarDecl col:5 a6 'int' cinit
VarDecl col:6 a7 'char' cinit
```

#### 13.02 other folds: const objects, string subscripts, compound literals, builtins, sizeof of calls
```c
const int ci = 3; int g; int f(void); int fa(int); struct R { char c[5]; } r(void);
int b1[ci];
enum { F1 = ci };
int b2["abc"[1] - 'a' + 1];
enum { F2 = "abc"[1] };
int b3[(int){3}];
int b4[__builtin_strlen("abc")];
enum { F3 = __builtin_strlen("abc") };
int b5[sizeof(f())];
int b6[sizeof(r().c)];
int b7[sizeof(fa(1, 2))];
int b8[(long)&g];
enum { F4 = (long)&g };
int b9[&g != 0];
enum { F5 = &g != 0 };
int b10[__builtin_constant_p(g) ? 1 : 2];
int b11[(int)1.5 + (int)2.5];
_Static_assert((int)(1.0 + 1.0) == 2, "");
_Static_assert(ci == 3, "");
int b12[0 && g];
int b13[1 || g];
```
```
t.c:2:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]  <ext_vla_folded_to_constant:ExtWarn>
t.c:4:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]  <ext_vla_folded_to_constant:ExtWarn>
t.c:6:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]  <ext_vla_folded_to_constant:ExtWarn>
t.c:11:21: error: too many arguments to function call, expected 1, have 2  <err_typecheck_call_too_many_args:Error>
t.c:1:43: note: 'fa' declared here  <note_previous_decl:Note>
t.c:12:5: error: variable length array declaration not allowed at file scope  <err_vla_decl_in_file_scope:Error>
t.c:13:13: error: expression is not an integer constant expression  <err_expr_not_ice:Error>
t.c:13:13: note: this conversion is not allowed in a constant expression  <note_constexpr_invalid_cast:Note>
t.c:14:9: warning: comparison of address of 'g' not equal to a null pointer is always true [-Wtautological-pointer-compare]  <warn_null_pointer_compare:Warning>
t.c:14:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]  <ext_vla_folded_to_constant:ExtWarn>
t.c:15:14: warning: comparison of address of 'g' not equal to a null pointer is always true [-Wtautological-pointer-compare]  <warn_null_pointer_compare:Warning>
t.c:20:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]  <ext_vla_folded_to_constant:ExtWarn>
t.c:21:5: warning: variable length array folded to constant array as an extension [-Wgnu-folding-constant]  <ext_vla_folded_to_constant:ExtWarn>
```
-pedantic adds:
```
t.c:3:13: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]  <ext_expr_not_ice:Extension>
t.c:5:13: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]  <ext_expr_not_ice:Extension>
t.c:15:13: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]  <ext_expr_not_ice:Extension>
t.c:18:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]  <ext_expr_not_ice:Extension>
t.c:19:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]  <ext_expr_not_ice:Extension>
```
-pedantic-errors makes errors of: `2:5 variable length array folded to constant array as an extension [-Wgnu-folding-constant]`; `3:13 expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`; `4:5 variable length array folded to constant array as an extension [-Wgnu-folding-constant]`; `5:13 expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`; `6:5 variable length array folded to constant array as an extension [-Wgnu-folding-constant]`; `14:5 variable length array folded to constant array as an extension [-Wgnu-folding-constant]`; `15:13 expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`; `18:16 expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`; `19:16 expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`; `20:5 variable length array folded to constant array as an extension [-Wgnu-folding-constant]`; `21:5 variable length array folded to constant array as an extension [-Wgnu-folding-constant]`

### 14. Implicit-conversion warnings: default, -Wconversion, unevaluated operands

#### 14.01 conversion warnings in sizeof (unevaluated) vs in a file-scope initializer vs in an array bound
```c
char c1 = 300;
int s1 = sizeof((char){300});
int s2 = sizeof(c1 = 300);
int s3[(char)300 + 300];
int s4 = sizeof(((char[1]){300}));
int s5[sizeof((char){300})];
```
```
t.c:1:11: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44 [-Wconstant-conversion]  <warn_impcast_integer_precision_constant:Warning>
t.c:3:16: warning: expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]  <warn_side_effects_unevaluated_context:Warning>
```
-pedantic: same.

#### 14.02 more default-on conversion diagnostics: enums, pointer-bool, null, out-of-range compares, shifts
```c
enum E { A } e; enum F { B } f; int g; int arr[2]; unsigned char uc; void fn(void);
enum F e1 = A;
int b1 = (_Bool)arr;
_Bool b2 = fn;
int c1 = sizeof(uc < 300);
int c2 = sizeof(uc == -1);
int c3 = 1 << 40;
int c4 = 1 << -1;
int c5 = sizeof(g << 40);
int c6 = (unsigned)-1 < 0;
int c7 = 1 / 0;
int c8 = sizeof(1 / 0);
_Bool b3 = 0.0;
int *p = (0, 0);
```
```
t.c:2:13: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum F' [-Wenum-conversion]  <warn_impcast_different_enum_types:Warning>
t.c:4:12: warning: address of function 'fn' will always evaluate to 'true' [-Wpointer-bool-conversion]  <warn_impcast_pointer_to_bool:Warning>
t.c:4:12: note: prefix with the address-of operator to silence this warning  <note_function_warning_silence:Note>
      fix-it:{4:12-4:12}:"&"
t.c:7:12: warning: shift count >= width of type [-Wshift-count-overflow]  <warn_shift_gt_typewidth:Warning>
t.c:8:12: warning: shift count is negative [-Wshift-count-negative]  <warn_shift_negative:Warning>
t.c:11:12: warning: division by zero is undefined [-Wdivision-by-zero]  <warn_remainder_division_by_zero:Warning>
t.c:11:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:14:11: warning: left operand of comma operator has no effect [-Wunused-value]  <warn_unused_comma_left_operand:Warning>
t.c:14:6: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int' [-Wint-conversion]  <ext_typecheck_convert_int_pointer:ExtWarn+DefaultError>
```
-pedantic: same.
`-Wconversion`:
```
t.c:2:13: warning: implicit conversion from enumeration type 'enum E' to different enumeration type 'enum F' [-Wenum-conversion]  <warn_impcast_different_enum_types:Warning>
t.c:4:12: warning: address of function 'fn' will always evaluate to 'true' [-Wpointer-bool-conversion]  <warn_impcast_pointer_to_bool:Warning>
t.c:4:12: note: prefix with the address-of operator to silence this warning  <note_function_warning_silence:Note>
      fix-it:{4:12-4:12}:"&"
t.c:7:12: warning: shift count >= width of type [-Wshift-count-overflow]  <warn_shift_gt_typewidth:Warning>
t.c:8:12: warning: shift count is negative [-Wshift-count-negative]  <warn_shift_negative:Warning>
t.c:11:12: warning: division by zero is undefined [-Wdivision-by-zero]  <warn_remainder_division_by_zero:Warning>
t.c:11:12: error: initializer element is not a compile-time constant  <err_init_element_not_constant:Error>
t.c:14:11: warning: left operand of comma operator has no effect [-Wunused-value]  <warn_unused_comma_left_operand:Warning>
t.c:14:6: error: incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int' [-Wint-conversion]  <ext_typecheck_convert_int_pointer:ExtWarn+DefaultError>
```

### 15. Prototype bounds that name parameters; expression __typeof__

#### 15.01 parameters in array bounds of later parameters
```c
void f1(int n, int a[n]);
void f2(int a[n], int n);
void f3(int n, int a[n][n]);
void f4(int n, int (*p)[n]);
void f5(int n, int a[static n]);
void f6(int n, char (*buf)[sizeof(n)]);
int (*fp)(int n, int a[n]);
typedef void T(int n, int a[n]);
void f7(int n, int a[n + 1], int b[*]);
void f8(double d, int a[d]);
void f9(int n, int a[n = 3]);
void f10(int n, int a[sizeof(int[n])]);
void f11(int n, int (*p)[n]) { }
void f12(int n, int a[__typeof__(n)]);
```
```
t.c:2:15: error: use of undeclared identifier 'n'  <err_undeclared_var_use:Error>
t.c:10:25: error: size of array has non-integer type 'double'  <err_array_size_non_int:Error>
t.c:14:23: error: expected expression  <err_expected_expression:Error>
```
-pedantic: same.
AST:
```
FunctionDecl col:6 f1 'void (int, int *)'
  ParmVarDecl col:13 used n 'int'
  ParmVarDecl col:20 a 'int *'
FunctionDecl col:6 invalid f2 'void (int, int)'
  ParmVarDecl col:13 invalid a 'int'
  ParmVarDecl col:23 n 'int'
FunctionDecl col:6 f3 'void (int, int (*)[n])'
  ParmVarDecl col:13 used n 'int'
  ParmVarDecl col:20 a 'int (*)[n]'
FunctionDecl col:6 f4 'void (int, int (*)[n])'
  ParmVarDecl col:13 used n 'int'
  ParmVarDecl col:22 p 'int (*)[n]'
FunctionDecl col:6 f5 'void (int, int *)'
  ParmVarDecl col:13 used n 'int'
  ParmVarDecl col:20 a 'int *'
FunctionDecl col:6 f6 'void (int, char (*)[4])'
  ParmVarDecl col:13 referenced n 'int'
  ParmVarDecl col:23 buf 'char (*)[4]'
VarDecl col:7 fp 'int (*)(int, int *)'
TypedefDecl col:14 T 'void (int, int *)'
FunctionDecl col:6 f7 'void (int, int *, int *)'
  ParmVarDecl col:13 used n 'int'
  ParmVarDecl col:20 a 'int *'
  ParmVarDecl col:34 b 'int *'
FunctionDecl col:6 invalid f8 'void (double, int)'
  ParmVarDecl col:16 used d 'double'
  ParmVarDecl col:23 invalid a 'int'
FunctionDecl col:6 f9 'void (int, int *)'
  ParmVarDecl col:13 used n 'int'
  ParmVarDecl col:20 a 'int *'
FunctionDecl col:6 f10 'void (int, int *)'
  ParmVarDecl col:14 used n 'int'
  ParmVarDecl col:21 a 'int *'
FunctionDecl col:6 f11 'void (int, int (*)[n])'
  ParmVarDecl col:14 used n 'int'
  ParmVarDecl col:23 p 'int (*)[n]'
FunctionDecl col:6 invalid f12 'void (int, int)'
  ParmVarDecl col:14 n 'int'
  ParmVarDecl col:21 invalid a 'int'
```

#### 15.02 expression __typeof__ / typeof at file scope
```c
int x; const int cx = 1; int arr[3]; void fn(int);
__typeof__(x) t1 = 1;
__typeof__(cx) t2 = 2;
__typeof__(arr) t3;
__typeof__(fn) t4;
__typeof__(&fn) t5;
__typeof__(x + 1.0) t6;
__typeof__(undeclared) t7;
__typeof__((void)0) t8;
__typeof__(arr[0]) t9;
__typeof__(cx + 0) t10;
__typeof__(int) t11;
__typeof__(struct Q { int q; }) t12;
```
```
t.c:8:12: error: use of undeclared identifier 'undeclared'  <err_undeclared_var_use:Error>
t.c:9:21: error: variable has incomplete type 'typeof ((void)0)' (aka 'void')  <err_typecheck_decl_incomplete_type:Error>
```
-pedantic: same.
AST:
```
VarDecl col:5 referenced x 'int'
VarDecl col:18 referenced cx 'const int' cinit
VarDecl col:30 referenced arr 'int[3]'
FunctionDecl col:43 referenced fn 'void (int)'
  ParmVarDecl col:49 'int'
VarDecl col:15 t1 'typeof (x)':'int' cinit
VarDecl col:16 t2 'typeof (cx)':'const int' cinit
VarDecl col:17 t3 'typeof (arr)':'int[3]'
FunctionDecl col:16 t4 'typeof (fn)':'void (int)'
  ParmVarDecl col:16 implicit 'int'
VarDecl col:17 t5 'typeof (&fn)':'void (*)(int)'
VarDecl col:21 t6 'typeof (x + 1.)':'double'
VarDecl col:24 invalid t7 'int'
VarDecl col:21 invalid t8 'typeof ((void)0)':'void'
VarDecl col:20 t9 'typeof (arr[0])':'int'
VarDecl col:20 t10 'typeof (cx + 0)':'int'
VarDecl col:17 t11 'typeof(int)':'int'
RecordDecl col:19 struct Q definition
  FieldDecl col:27 q 'int'
VarDecl col:33 t12 'typeof(struct Q)':'struct Q'
```

### 16. Implicit conversion nodes in the AST (what the declaration becomes)

#### 16.01 implicit casts in file-scope initializers
```c
int g; int arr[3]; void f(void); void *vp = 0; const int *cp = &g; _Bool b1 = &g; _Bool b2 = 5; char c = 65; double d = 1; float fl = 1.0; long l = 'a'; int *ip = (void *)0; void (*fp)(void) = f; char *s = "ab"; unsigned u = -1; int e = 2.0;
```
```
t.c:1:80: warning: address of 'g' will always evaluate to 'true' [-Wpointer-bool-conversion]  <warn_impcast_pointer_to_bool:Warning>
```
AST:
```
VarDecl col:5 used g 'int'
VarDecl col:12 arr 'int[3]'
FunctionDecl col:25 used f 'void (void)'
VarDecl col:40 vp 'void *' cinit
  ImplicitCastExpr 'void *' <NullToPointer>
    IntegerLiteral 'int' 0
VarDecl col:59 cp 'const int *' cinit
  ImplicitCastExpr 'const int *' <NoOp>
    UnaryOperator 'int *' prefix '&' cannot overflow
      DeclRefExpr 'int' lvalue Var 'g' 'int'
VarDecl col:74 b1 '_Bool' cinit
  ImplicitCastExpr '_Bool' <PointerToBoolean>
    UnaryOperator 'int *' prefix '&' cannot overflow
      DeclRefExpr 'int' lvalue Var 'g' 'int'
VarDecl col:89 b2 '_Bool' cinit
  ImplicitCastExpr '_Bool' <IntegralToBoolean>
    IntegerLiteral 'int' 5
VarDecl col:102 c 'char' cinit
  ImplicitCastExpr 'char' <IntegralCast>
    IntegerLiteral 'int' 65
VarDecl col:117 d 'double' cinit
  ImplicitCastExpr 'double' <IntegralToFloating>
    IntegerLiteral 'int' 1
VarDecl col:130 fl 'float' cinit
  ImplicitCastExpr 'float' <FloatingCast>
    FloatingLiteral 'double' 1.000000e+00
VarDecl col:145 l 'long' cinit
  ImplicitCastExpr 'long' <IntegralCast>
    CharacterLiteral 'int' 97
VarDecl col:159 ip 'int *' cinit
  ImplicitCastExpr 'int *' <NullToPointer>
    CStyleCastExpr 'void *' <NullToPointer>
      IntegerLiteral 'int' 0
VarDecl col:182 fp 'void (*)(void)' cinit
  ImplicitCastExpr 'void (*)(void)' <FunctionToPointerDecay>
    DeclRefExpr 'void (void)' Function 'f' 'void (void)'
VarDecl col:203 s 'char *' cinit
  ImplicitCastExpr 'char *' <ArrayToPointerDecay>
    StringLiteral 'char[3]' lvalue "ab"
VarDecl col:222 u 'unsigned int' cinit
  ImplicitCastExpr 'unsigned int' <IntegralCast>
    UnaryOperator 'int' prefix '-'
      IntegerLiteral 'int' 1
VarDecl col:234 e 'int' cinit
  ImplicitCastExpr 'int' <FloatingToIntegral>
    FloatingLiteral 'double' 2.000000e+00
```

