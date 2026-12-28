# Function bodies: Clang 18's diagnostics and trees

Measured 2026-12-27 on x86-64 Linux with Ubuntu clang 18.1.3 (`-fsyntax-only
-fno-color-diagnostics -fno-caret-diagnostics`), for part 2 ("Bodies") of
`doc/superpowers/specs/2026-12-26-parser-bodies-design.md`. What `2026-12-26-recovery.md` has on
expressions with errors is not repeated here.

How to read it:
- **Every input shown was run** (3,255 rows, by a script that wrote the tables itself). What comes
  from Clang's sources is marked (source).
- Each input ran four times or more: `-std=c11`, with `-pedantic`, with `-pedantic-errors`, and
  where the table allows it with `-std=gnu17` (Clang's default) and with `-std=c11
  --target=arm64-apple-macos14`. A line `gnu17:` or `macOS:` in a cell gives the whole output
  there, where it differs; no such line in a table that ran them means that it is the same. Tables
  that ran them: `1-case`, `1-cond`, `1-decl-as-body`, `1-for`, `1-labels`, `1-outside`,
  `1-ret-int`, `1-ret-stack`, `1-ret-types`, `1-ret-void`, `1-switch`, `2-next2`, `3-storage`,
  `4-bounds2`, `4p-part5`, `5-main`, `7-complit2`, `7-switch-enum`, `9-errors2`.
- A diagnostic is `column KIND text [flag]`, `line:column` where the input has several lines
  (`⏎`). Columns are those of the input in the first column of the table, after the line `void
  f(void) {` (or the wrapper named above the table) and before a line `}`. `end:1` is that closing
  brace, `head:` the wrapper's line, `prelude` a place in the declarations before it.
- The order is Clang's. The kinds, found by comparing the runs:

| | kind | default | `-pedantic` | `-pedantic-errors` |
|---|---|---|---|---|
| `E` | error | error | error | error |
| `D` | error with a flag (can be lowered) | error | error | error |
| `W` | warning | warning | warning | warning |
| `X` | extension warning | warning | warning | error |
| `P` | extension | nothing | warning | error |
| `F` | fatal error | | | |
| `N`, `PN` | note; note of a `P` | | | |

- Trees come from `-Xclang -ast-dump`, addresses and ranges removed. `Imp`: ImplicitCastExpr;
  `Ref`: DeclRefExpr; `{...}` the children; `<<<NULL>>>` an absent one.
- No input crashed Clang except the deep nesting of part 8.
- The prelude of the tables wrapped in `void f(void) {` (additions are named with the table):

```c
int i, j, k; unsigned u; long l; _Bool b; char c; double d; float fl; int *p; void *vp; char *cp;
const int ci = 1; volatile int vi; _Atomic int ai; int arr[3]; struct S { int a, b; } s, s2, *ps;
union U { int a; double d; } un; struct I; extern struct I inc; struct I *pi; enum E { EA, EB, EC
= 5 } e; _Complex double cd; int f0(void); int f1(int); void fv(void); struct S fs(void); int
(*fp)(int); __attribute__((noreturn)) void die(void);
```

**The part a diagnostic belongs to** is in the list of all diagnostics, appendix A: 2 (this part),
4 (the whole function; statement warnings), 5 (GNU C), or "exists" (stage 1 has its text).

## 1. Statements

### 1.1 Conditions (6.8.4.1p1, 6.8.5p2)

- `if`, `while`, `do`, `for`: one text, `statement requires expression of scalar type ('T'
  invalid)`, at the **keyword of the statement**, not at the expression. For `do` it is the `do`.
  The type is named as the operand has it (`'void'`, `'struct S'`, the incomplete `'struct I'`).
- Arrays, functions and strings decay and are allowed; the warning `-Wpointer-bool-conversion`
  comes as at file scope, not for a string literal. `if (0.5)` gives `-Wliteral-conversion`
  (`changes value from 0.5 to true`), `if (1.0)` nothing.
- **In the tree a condition is not converted to `_Bool` or `int`:** it is the value after the
  usual lvalue conversion and decay, `Imp 'double' <LValueToRValue>`, `'int *'
  <ArrayToPointerDecay>`, `<AtomicToNonAtomic>`. The design's "conversion of a condition to a
  value" is this and no more.
- A bad condition leaves the statement, with `RecoveryExpr '_Bool'` over the expression (without
  children where the parser had none, as in `if ()`). An undeclared identifier and `1 = 2` leave
  their own. **But `do ... while (s);` leaves no statement at all,** though its condition is
  reported.

### 1.2 `switch`, `case`, `default` (6.8.4.2)

- The operand: `statement requires expression of integer type ('T' invalid)`, at `switch`; arrays
  and functions are named before decay (`'int[3]'`). `_Bool` and any comparison or logical
  operator: `W switch condition has boolean value [-Wswitch-bool]` at `switch` (part 4).
- The tree has the promotion as a cast: `char` `Imp 'int' <IntegralCast>`, `enum E` `Imp 'unsigned
  int' <IntegralCast>`. The `case` constant is `ConstantExpr` of its own type, below an `Imp
  <IntegralCast>` to the promoted type if that differs (`switch (l) { case 1:`: `Imp 'long' {
  ConstantExpr 'int'`; `switch (c) { case 1:`: only `ConstantExpr 'int'`).
- The constant: a type that is not integer is `E integer constant expression must have integer
  type, not 'double'`; a value that can be folded is `P` (`case ci:`, `case (1, 2):`), no value is
  `E expression is not an integer constant expression`. As everywhere in stage 1.
- **The conversion warns only if the value changes in the type before the promotion:** `overflow
  converting case value to switch condition type (300 to 44) [-Wswitch]` for a `char` operand,
  `(4294967296 to 0)` for `int`; `case 0xffffffff:` of an `int` and `case -1:` of an `unsigned`
  give nothing, and are equal to `-1` and `0xffffffff` for duplicates.
- Duplicates: `E duplicate case value '1'` at the later constant, with `N previous case defined
  here` at the **nearest earlier one** (three equal: second against first, third against second).
  If either constant is written as a name: `duplicate case value: '1' and 'EB' both equal '1'`,
  the earlier spelling first; two equal names: `duplicate case value 'EA'`.
- **Two `default`: the error is at the earlier one and the note at the later one,** and with three
  the later pair comes first (source: Clang chains the labels in front of its list). The overflow
  warnings come in that reversed order too: `case 256: ; case -1:` of an `unsigned char` reports
  `-1` first.
- A `switch` with a duplicate `case` or `default` **is not in the tree**, body included; nothing
  else is lost, as the body was parsed and checked. A `case` whose constant is an error leaves the
  statement on it, without the `case`.
- After an operand with an error the duplicate check does not run: `switch (nope) { case 1: ; case
  1: ; }` reports only `nope`; the same with `switch (d)` (a `double`), `switch (i[1])` and
  `switch (1 +)`, though their operand in the tree is a `RecoveryExpr 'int'`.
- `case`, `default` outside: `'case' statement not in switch statement`, after the constant's own
  error; the statement on the label is kept. The constant of a `case` that has no `switch` is not
  checked (`case 1.0: ;` gives the one error), but an undeclared identifier in it is reported.
- A constant operand without a match, `switch (1) { case 2: ; }`: `W no case matching constant
  switch condition '1'`, **which has no flag** (part 4).

### 1.3 Loops, `for`

- The first clause of `for` may be a declaration of any kind; what is wrong is reported at the
  name: `declaration of non-local variable in 'for' loop` for each `static`, `extern` or thread
  object, `non-variable declaration in 'for' loop` for a `typedef`, function or tag **only if the
  declaration declares no object** (one report). So these pass in silence:

| input | breaks C11 6.8.5p3, as it |
|---|---|
| `for (int x, g(void); ; ) { }` | declares a function |
| `for (struct Q { int a; } q; ; ) { }` | declares a tag |
| `for (enum { X1 } x = X1; ; ) { }` | declares an enumerator |

- `for (int; ; )` is the usual `X declaration does not declare anything`.
- `for (_Static_assert(1, ""); ; )` and `for (__extension__ int x = 0; ; )` are syntax errors; an
  attribute before the declaration is allowed.
- The declaration has a scope of its own around the body: `{ int x = 1; }` in the body hides it in
  silence; `for (int f0 = 1; ...)` may hide anything.
- The clauses that are expressions are expression statements (unused results are reported) and get
  the lvalue conversion: `for (s; ; arr)` is `{Imp 'struct S' <LValueToRValue>, ...,  Imp 'int *'
  <ArrayToPointerDecay>, ...}`. ForStmt has five children: first, **a condition variable always
  NULL in C**, condition, third, body.
- `break` and `continue` outside: `'break' statement not in loop or switch statement`, `'continue'
  statement not in loop statement`, no statement left in the tree.

### 1.4 Labels, `goto`

- `E redefinition of label 'L'`, `N previous definition is here`, always against the first. The
  second label is dropped, its statement stays.
- `E use of undeclared label 'L'` **at the closing brace, once per label, at its first `goto`**,
  after all other errors of the body and before the warnings of 7.1. There is no correction of the
  spelling. GotoStmt stays.
- A label nobody uses: nothing by default (`-Wunused-label` is off).
- A label at the end of a block, `X label at end of compound statement is a C23 extension
  [-Wc23-extensions]`, at the `}`; before a declaration (also `case 1: int x;`, `L: typedef ...`,
  `L: _Static_assert`): `X label followed by a declaration is a C23 extension [-Wc23-extensions]`,
  at the declaration, once for `L: L2: int x;`. Both are the same with `-std=c11` and by default,
  warnings, errors with `-pedantic-errors` only. The tree has `LabelStmt {NullStmt}` and
  `LabelStmt {DeclStmt}`.
- A typedef name, an object's name and a parameter's name may all be labels (`T: ; goto T;`).
- `goto 1;` is `expected identifier` and **then `1;` is parsed as a statement**; `goto;` skips.

### 1.5 A declaration where only a statement may stand: Clang 18 accepts it

`if (i) int x;`, `while (i) int x;`, `do int x; while (i);`, `for (;;) typedef int T;`, `if (i) ;
else int x;`, `switch (i) int x;` give **nothing, even with `-pedantic-errors`**. The tree has a
DeclStmt as the body, in a scope of its own. C11 6.8.4 and 6.8.5 want a statement, and 6.8.2 makes
a declaration a block item only: this breaks a syntax rule, for which a diagnostic is required
(5.1.1.3). GCC 13 says `expected expression before 'int'`; Clang 23, present on this machine, says
`error: expected expression` for each. With `if (i) L: int x;` Clang 18 gives the extension of
1.4.

### 1.6 `return` (6.8.6.4)

- No value in a function that returns one: `D non-void function 'f' should return a value
  [-Wreturn-type]`, at `return`.
- A value in a `void` function: `D void function 'f' should not return a value [-Wreturn-type]` at
  `return`; if the value is of type `void`, `P void function 'f' should not return void expression
  [-Wpedantic]`. 6.8.6.4p1 forbids both alike. In the tree the value of the first gets `Imp 'void'
  <ToVoid>`, the `void` one nothing.
- Otherwise the conversion is the assignment conversion, with the texts of stage 1's function in
  the variant `returning 'A' from a function with [incompatible] result type 'B'`, all at the
  expression: rows in B.1. The result type is without its qualifiers (`const int`, `volatile
  struct S`), except `_Atomic`: the value is converted with `Imp '_Atomic(int)'
  <NonAtomicToAtomic>`. `_Bool`: `<IntegralToBoolean>`, `<PointerToBoolean>`.
- An incompatible value leaves `ReturnStmt {RecoveryExpr 'int'}` with the function's type.
- `X function cannot return qualified void type 'const void' [-Wqualified-void-return-type]` is
  stage 1's.
- `return { 1 };` is `expected expression`.
- In a `noreturn` function each `return` has `W function 'f' declared 'noreturn' should not return
  [-Winvalid-noreturn]`, before the others (part 4, but it needs no walk).
- The address of a local object: `W address of stack memory associated with local variable 'x'
  returned [-Wreturn-stack-address]`, `parameter 'x'`, at the object's name. Clang looks through
  parentheses, casts (also to an integer), `&`, `*`, subscripts, members, `+`, `-`, the right side
  of a comma, both branches of `?:` (**one warning for each**) and `__builtin_choose_expr`; not
  through assignments, variables (`int *q = &x; return q;`), statement expressions, structures or
  a conversion to `_Bool`. It is **not given for compound literals** (`return &(int){1};` is
  silent and wrong), nor in a `void` function. It is given in code that is not reached. `&&L`: `W
  returning address of label, which is local`.

## 2. Syntax errors and recovery

`i = (1 = 2);` follows each input in the tables of B.2 as a probe: its error shows that what
follows is checked.

### 2.1 A missing `;`

| after | text, at the end of the token before | then |
|---|---|---|
| an expression | `expected ';' after expression` | goes on with the next token, as a new statement |
| `_Static_assert(1, "")` | `expected ';' after '_Static_assert'` | the same |
| `return 1`, `goto L`, `break`, `continue` | `expected ';' after return statement`, ... | **skips to the next `;` or to the `}`** |
| `do ; while (i)` | `expected ';' after do/while statement` | the same |
| **a declaration** | `expected ';' at end of declaration` | goes on **only if the next token begins a declaration**; else skips past the next `;`, or to the `}` |
| `struct Q { int a; } q i = 1;` | `expected ';' after struct`, at the `}` | `q` begins a new declaration |

- The skip of `return` and the others leaves the `;` where it is: the tree has a NullStmt more
  (`return 1 2;` is `ReturnStmt; NullStmt`). Skipping takes `{ }`, `( )`, `[ ]` as one.
- `break` and `continue` outside a loop have already reported an error and left nothing: a missing
  `;` is not reported and nothing is skipped (`break i = (1 = 2);` checks the assignment). `return
  +;` skips.

So `int x ⏎ y = 1;` loses the assignment, and `int x ⏎ int y;` declares both. The design's "a
missing `;` is reported and the statement goes on" is right for expression statements only.

`i = 1];` and `i = 1:` have their own text (`extraneous ']' before ';'`; the `:` is taken as `;`).
`i j k;` is three statements, two errors. `int x 1;` is one error, and the 1 is skipped.

### 2.2 Brackets of statements

- `(` missing: `expected '(' after 'if'` (`'switch'`, `'while'`, `'do/while'`, `'for'`), at the
  next token, **and all is skipped to the next `;`**; a block is skipped as one, and what follows
  it up to the `;` too (`if i { } i = (1 = 2);` loses the probe).
- `)` missing: `expected ')'`, `N to match this '('`, then skipped in the same way.
- One `)` too many: `extraneous ')' after condition, expected a statement`; the body is parsed.
- `if (i;) { }`: `unexpected ';' before ')'`, all fine after it. `if () { }`, `if (1 +) { }`, `if
  (int x) { }`: `expected expression`, the condition is a `RecoveryExpr '_Bool'`, **the body and
  the `else` are parsed and checked**.
- `do` without `while`: `expected 'while' in do/while loop` at the token found, `N to match this
  'do'`; no statement, and skipped to the next `;` (`do i = 1; j = 2; i = 3;` keeps `i = 3;`). If
  the body left nothing, neither the error nor the skipping.
- `for`: a missing `;` is `expected ';' in 'for' statement specifier`, once for each that is
  missing (`for () { }`: `expected expression` and one of these; `for (i) { }`: two), the body is
  parsed and the statement is in the tree. A `;` after the third clause: `unexpected ';' before
  ')'` (`for (;;;)`: `expected expression` before it). More after it: `expected ')'` with its
  note, then skipped.
- **An error inside a clause of `for` loses nothing:** each of `for (nope; nope2; nope3) nope4;`
  and `for (i[1]; i[1]; i[1]) i[1];` is reported.

### 2.3 Statements in statements

What a statement becomes when its part is "nothing" (nothing: `2026-12-26-recovery.md`, 1.1):

| the part that is nothing | tree |
|---|---|
| condition of `if`, `while`, `do`, operand of `switch` | `RecoveryExpr '_Bool'`, `'int'`; the statement stays |
| condition of `for` (`i[1]`, `1 +`) | **no statement** |
| first or third clause of `for` | as if absent; the statement stays |
| body of `while`, `for`, `switch`, `do` | no statement |
| body of `if` without `else`, or both bodies | no statement |
| one of the two bodies of `if`/`else` | NullStmt in its place |
| the statement on a label, `case`, `default` | NullStmt in its place |
| the constant of `case` | the statement alone |

- `if (i) }`: `expected statement` at the `}`; the brace closes the block all the same.
- A stray `else`: `expected expression`, skipped past the `;` (`else { }` loses what follows up to
  the next `;`). A stray `)`, `]`, `:`, `.` the same.
- `}` too many: `extraneous closing brace ('}')` at file scope; until then what follows the brace
  is parsed as declarations (`i = (1 = 2);` there: implicit `int` and a definition of `i`).
- `while` at file scope has a text of its own: `while loop outside of a function` (also in `do ;
  while (i);`). The other keywords are `expected identifier or '('`. All skip the statement and go
  on.

### 2.4 A name where a type was meant

`nope x;`, `undef_t x, y;`, `nope x = 1;` in a block: **one** `use of undeclared identifier
'nope'`, skipped to the `;` (at file scope the text is `unknown type name`). `nope *x;` is an
expression: two undeclared identifiers. `nope(1) i;` is an implicit call, a missing `;`, and the
statement `i;`. `unsigned nope x;` declares `nope`, then the error of 2.1.

### 2.5 The end of the file and the next function

- End of file: the open statement reports what it wants (`expected expression`, `expected ';'
  ...`), then `expected '}'` with `N to match this '{'` for each open brace, inner first. The
  function stays, with what was parsed; labels without a definition are reported.
- **A missing `}` makes the next function a nested one:** `function definition is not allowed
  here` at its `{`, **its body is skipped unchecked**, and at the end `expected '}'`. One error
  for each function that follows; the declarations between them are checked.
- A body with errors does not disturb the next function, but for `f1(1,;` and `f1(;`: an open
  parenthesis after "nothing" skips to the end of the file (the deviation the design has already).
- `void f(void) i = 1; }`: `expected function body after function declarator`, at the token,
  skipped past the next `;`.
- A nested definition: `function definition is not allowed here`, and the function is **not
  declared**: a call of it later in the block is an implicit declaration.

## 3. Declarations in blocks

### 3.1 Storage classes

| | without initializer | with |
|---|---|---|
| none, `auto`, `register` | any complete type | any expression |
| `static` | allowed; `int x[]`: error | constant: `initializer element is not a compile-time constant` |
| `extern` | anything goes, also incomplete types and `void` | `E declaration of block scope identifier with linkage cannot have an initializer`, at the name |
| `_Thread_local` alone | `E '_Thread_local' variables must have global storage`, at the specifier | |
| `_Thread_local` with `static`, `extern` | allowed | constant; error as for `extern` |
| `typedef` | | `illegal initializer (only variables can be initialized)` |

- `int x[];`: `definition of variable with array type needs an explicit size or an initializer`,
  at the name (6.7p7): there are no tentative definitions. `void x;`, `struct I x;`: `variable has
  incomplete type`, at the name, with the note.
- The declared object is in scope in its own initializer (`int x = x + 1;`: nothing by default, in
  every form), and not yet in its own bound (`int x[sizeof x]`: undeclared).
- Functions: `static`: `function declared in block scope cannot have 'static' storage class`;
  `auto`, `register`: `illegal storage class on function`, both at the specifier (C11 6.7.1p7).
  `extern`, `inline`, `_Noreturn` are allowed.
- `register`: `E address of register variable requested`, at the object's name: for `&x`, for
  **every use of an array that decays, `x[1]` included**, for `&t.a`; `sizeof x` and `t.a[1]` of a
  member array are allowed.
- An `extern`, `static` or local object with an error in its declaration is kept as an invalid
  declaration; its uses are silent.
- Implicit `int` as at file scope (`const x = 1;`, `static x;`, `auto x;`), but `x;` is an
  expression.
- Attributes: `section`, `weak`, `alias` depend on storage (rows in B.3).

### 3.2 Linkage of local declarations (6.2.2, 6.7p3)

- A local declaration with linkage is compared with **every other declaration of the entity, of
  closed blocks and other functions included**, and later ones at file scope are compared with it.
  The text at a block's declaration is `redeclaration of 'x' with a different type: 'float' vs
  'int'`, at a definition at file scope `redefinition of 'x' with a different type`; the note is
  at an earlier one.
- The type is that of the entity, but **the composite type made in a block does not leave it:**
  after `extern int x[]; void f(void) { extern int x[3]; }` the size is still unknown.
- With and without linkage in the same scope: `extern declaration of 'x' follows non-extern
  declaration`, `non-extern declaration of 'x' follows extern declaration`, `non-static
  declaration of 'x' follows static declaration`, `static declaration ... follows non-static
  declaration`.
- A hidden declaration is seen through: `int x; void f(void) { float x; { extern float x; } }` is
  an error against the file scope's. `static int x; void f(void) { int x; { extern int x; } }` is
  silent: 6.2.2p7 makes it undefined.
- Kinds: `extern int x;` in a block against a function `x` of the file scope, and the reverse, is
  `redefinition of 'x' as different kind of symbol`; against a typedef name or an enumerator of
  the file scope nothing. `extern int f;` inside `f` is the same error.
- A name declared only in a closed block is not visible: a use is undeclared, a call is an
  implicit declaration **that is then checked against the closed block's prototype** (`too few
  arguments`, note there).

### 3.3 Implicitly declared functions

- `D call to undeclared function 'g'; ISO C99 and later do not support implicit function
  declarations`, **once per block**: the declaration belongs to the innermost `{ }`, so `{ g(); }
  g();` reports twice and each function reports again, but `if (g()) { } g();` once, although the
  `if` has a scope of its own for tags.
- It is `extern int g()` for all later declarations: `int g(void) {...}` is compatible, `float
  g(void)`, `void g(void)`, `int g(float)` are `conflicting types for 'g'` with `N previous
  implicit declaration is here`, `static int g(void)` is `static declaration ... follows
  non-static`.
- Known library functions get their type and the `include the header` note. `g;` without a call is
  undeclared, `(g)()` too.

### 3.4 Scopes, tags, enumerators, typedef names

- The parameters are in the scope of the outermost block: `void f(int a) { int a; }` is a
  redefinition, in `{ { int a; } }` not. So are the tags and enumerators declared in the parameter
  list (`struct S { int y; }` in the body: `redefinition of 'S'`).
- `for`, `if`, `while`, `switch`, `do` have their scopes (6.8.4p3, 6.8.5p5): a tag declared in the
  condition or in a body without braces is not visible afterwards.
- `struct Q;` in a block declares a new type, `struct Q *y;` only if none is visible. Two types of
  one name print alike: `incompatible pointer types assigning to 'struct I *' from 'struct I *'`.
- Typedef names: an object of a block hides one from its declarator on, `T T;` works, `T T = 1, x;
  T y;` fails at `y`. **`T x;` when `T` is hidden by an object is `expected ';' after
  expression`**, then `x` undeclared and `T` unused. `T(x);` declares `x`. `T = 1;`, `T.a`, `T ? 1
  : 2;`: `expected identifier or '('`. In one block a typedef name and an object clash
  (`redefinition of 'T' as different kind of symbol`); the same typedef twice is allowed (C11).
- `;` is a null statement and not a declaration. `struct S;`, `int;`, `_Static_assert` as at file
  scope. `int;` leaves no DeclStmt, `struct S;` one.

### 3.5 At the end of the file: functions used and not defined

`static int g(void); void f(void) { g(); }`: `W function 'g' has internal linkage but is not
defined [-Wundefined-internal]`, at the declaration, `N used here`. `inline int g(void);` used: `W
inline function 'g' is not defined [-Wundefined-inline]`. In the order of the first uses, after
everything else, only if the file has no error; not for a use that is not evaluated (`sizeof g()`,
`_Generic`), but for one in `if (0)`. **No part of the design has them.** They need the mark
"used" on the declaration, and its first place. A use at file scope counts too (`int (*p)(void) =
g;`), where subc is silent today.

## 4. Variable length arrays

### 4.1 Which bounds are folded

With `n` a parameter and `const int cn = 3;`. The design's examples are all confirmed:

| declaration | with `n` | with `cn` |
|---|---|---|
| `int x[N];`, `register`, `for (int x[N];` | variable length | **variable length** |
| `static int x[N];`, `_Thread_local static` | `E variable length array declaration cannot have 'static' storage duration` | `X` folded |
| `extern int x[N];` | `E variable length array declaration cannot have 'extern' linkage` | `X` folded |
| `int x[N] = { 1 };`, `char x[N] = "a";` | `E variable-sized object may not be initialized`, at the bound; for a string at the name | `X` folded, at the name |
| `int x[N] = { };` | **allowed**, `P` of the empty braces only | `X` folded |
| `(int[N]){ 1 }` | the same error, at the `(` | `X` folded |
| member `int m[N];`, `int (*m)[N];` | `E fields must have a constant size: 'variable length array in structure' extension will never be supported` | `X` folded |
| `static int (*x)[N];` | allowed | allowed, not folded |
| `extern int (*x)[N];` | `E variably modified type declaration cannot have 'extern' linkage` | `X` folded |
| `int (*g(void))[N];` | `E function declaration cannot have variably modified type` | **the same error** |
| `typedef int T[N];` | allowed | allowed, not folded |
| `static T x;`, `extern T x;`, `T x = { 1 };`, member `T x;` | errors as above | **the same errors** |
| `static T *x;` / `extern T *x;` | allowed / error | allowed / error |
| `int x[][N] = { { 1 } };` | `E variable-sized object ...`, once for each row | **the same error** |

`X` is `variable length array folded to constant array as an extension [-Wgnu-folding-constant]`,
at the name; all bounds of a declarator are folded together (`static int x[cn][cn]`), or none
(`x[cn][n]`: the error). C11 allows none of the folded forms (6.7.6.2p2, 6.7.2.1p9, 6.7.9p3,
6.5.2.5p1).

- **Only the bound's form decides, not its value:** `cn`, `ci` of the file scope, `sn`, `cn + 1`
  are no integer constant expressions, nor are `1 ? 3 : n` and `0 && n`, so the array is of
  variable length and `_Static_assert(sizeof x == 12, "")` fails. `K` (an enumerator), `(int)1.5`,
  `sizeof(n)` and `__builtin_strlen("abc")` are constants.
- A bound that divides by zero, `int x[1 / 0];`, is of variable length without a word; `static`
  gives the error of variable length.
- Negative and zero: `int x[-1];` is stage 1's error, `int x[-cn];`, `int x[cn - 5];` nothing,
  `int x[cn - 3];` nothing; `static int x[-cn];` is the error of variable length, and with
  `static` the last is folded, to a length of 0 without the pedantic warning of `int x[0]`.
- `E size of array has non-integer type 'double'` as at file scope. **Warnings about the operators
  of a bound are not given** (`int x[n << 40];` is silent), but for `sizeof(int[n << 40])`.

### 4.2 Uses

- `sizeof` of a variable length array or type is no constant: `static int x = sizeof v;`, `enum`,
  `case`, a bit-field: the errors of stage 1. `sizeof(int[n++])` is silent, `sizeof v[n++]` warns
  that the side effect is lost (`v[...]` is an `int`, not evaluated). In the tree the expression
  of the bound stands below `sizeof(int[i])` and in a `TypedefDecl`; **`VarDecl x 'int[i]'` does
  not show it**.
- `typedef int T[n]; typedef int T[n];` in one scope: `E redefinition of typedef for
  variably-modified type 'int[n]'`. In an inner block allowed.
- `_Generic(v, int[n]: 1, ...)`: `type 'int[n]' in generic association is a variably modified
  type`.
- Pointers to arrays of variable length are compatible with each other and with constant ones:
  `int (*q)[3] = &v;`, `int (*q)[m] = &v;` are silent.
- `q - q` for `int (*q)[n]`: `W subtraction of pointers to type 'int[n]' of zero size has
  undefined behavior [-Wpointer-arith]`. **The array is not of zero size: Clang's mistake.** I
  recommend not to copy it.
- `goto`, `case` into the scope: `E cannot jump from this goto statement to its label`, `cannot
  jump from switch statement to this case label`; notes `jump bypasses initialization of variable
  length array`, `... of VLA typedef` (part 4). `int x[cn]` counts, as it is of variable length.

### 4.3 Parameters

- `int a[n]` with an earlier parameter `n` is `int *a`; the bound may have side effects. With a
  later one `n` is undeclared, or a file scope's `n`. `sizeof a`: `W sizeof on array function
  parameter will return size of 'int *' instead of 'int[n]' [-Wsizeof-array-argument]`, `N
  declared here`.
- `[*]` in a definition: `E variable length array must be bound in function definition`, at the
  `[`; in a K&R declaration list, a `typedef` or a return type: `star modifier used outside of
  function prototype`.
- `static` and qualifiers as in stage 1; the qualifier is the pointer's: `a++` of `int a[const]`
  is `cannot assign to variable 'a' with const-qualified type 'int *const'`.
- `int (*f(int n))[n]`: `n` is undeclared in the return type; with an `n` of the file scope the
  error of 4.1.

## 5. Function definitions

### 5.1 In general

- Not a function's declarator before `{`: `expected ';' after top level declarator`, at the end of
  the declarator (`F f { }` with a typedef name of function type, `int f { }`, `int (*f)(void) {
  }`).
- `typedef int f(void) { }`: `function definition declared 'typedef'`; the body is parsed.
- Redefinition: `redefinition of 'f'`, `N previous definition is here`; with another type
  `conflicting types for 'f'`. **The second body is parsed and checked.**
- A parameter without a name: `X omitting the parameter name in a function definition is a C23
  extension [-Wc23-extensions]` at the `,` or `)` after it, one for each. C11 6.9.1p5 wants a
  name. A redefined parameter (`int a, int a`) loses its name and gets this one too.
- Incomplete: parameter `variable has incomplete type 'struct I'` at its name, result `incomplete
  result type 'struct I' in function definition` at the function's name. Both are allowed in a
  declaration. With an incomplete `enum N` as result, `return 0;` is one more error.
- A definition with `()`: no prototype, `P` of `-Wstrict-prototypes`. Later calls with arguments:
  `W too many arguments in call to 'f'` at the first one too many (no flag) and then `W passing
  arguments to 'f' without a prototype is deprecated ... [-Wdeprecated-non-prototype]` at the
  call.
- `inline`: `W non-constant static local variable in inline function may be different in different
  files [-Wstatic-local-in-inline]` with `N use 'static' to give inline function 'f' internal
  linkage`; a use of a file scope `static`: `P static variable 'y' is used in an inline function
  with external linkage [-Wstatic-in-inline]`, **also inside `sizeof`** and for a constant. C11
  6.7.4p3 forbids both, in an inline definition. New with bodies.
- Attributes after the declarator (`-Wgcc-compat`), `__builtin_abs` defined (`definition of
  builtin function`): rows in B.5.
- `main`: every rule is stage 1's, but **`return` types depend on `-std`**: `void main(void)` is
  `E 'main' must return 'int'` with `-std=c11`, `X return type of 'main' is not 'int'
  [-Wmain-return-type]` and a note with `gnu17`; `const int main` is an error in the first and
  silent in the second. Four parameters are an error on Linux, allowed on macOS, five are an error
  on both. The end of `main` without `return` is silent.

### 5.2 K&R

- Every one has `W a function definition without a prototype is deprecated in all versions of C
  and is not supported in C23 [-Wdeprecated-non-prototype]`, on by default, at the function's
  name, after the errors of its declaration list.
- Not declared in the list: `D parameter 'a' was not declared, defaults to 'int'; ISO C99 and
  later do not support implicit int [-Wimplicit-int]`, at the name in the identifier list, before
  that warning, **from the last one to the first**, and before the implicit `int` of the result.
- In the list and not a parameter: `parameter named 'b' is missing`. Twice: `redefinition of
  parameter 'a'`. An initializer: `expected ';' at end of declaration`. Any storage class but
  `register`: `invalid storage class specifier in function declarator`. No declarator:
  `declaration does not declare a parameter`. `;;` ends the list: `expected function body after
  function declarator`. An unknown type name in it is that error too, not `unknown type name`.
- A declaration list after a prototype, `int f(int a) int a; { }`: `expected ';' after top level
  declarator`, then the block is `expected identifier or '('`.
- An identifier list in a declaration: `a parameter list without types is only allowed in a
  function definition`.
- Tags in the list: `declaration of 'struct S' will not be visible outside of this function`. **An
  enumerator declared there is not visible in the body** (`void f(a) enum { X } a; { a = X; }`:
  undeclared). C11 6.2.1p4 gives it the body's scope.
- **The function's type: FunctionDecl has the prototype `'int (double)'` made of the promoted
  parameter types** (`float a` gives `double`, `char a` gives `int`), a reference to it has `'int
  ()'`, the parameters their own types. The design says "no prototype": right for the reference.
- **Calls are checked against the promoted types** once the body begins, in the body of the
  function itself too: the 1 of `f(1)` becomes `Imp 'double'`, a wrong type is the error of a
  prototype. A wrong number is `W too few arguments in call to 'f'` (at the `)`), `too many
  arguments in call` (at the first one too many), without a flag, **not inside the function's own
  body**.
- Pointers to it: compatible with a prototype of the promoted types; `int (*p)(float) = f;` for
  `float a` is an error, `int (*q)(double) = f;` is not. `int (*p)(int, int) = f;` with one
  parameter is silent.
- An earlier prototype: the unpromoted type is `X promoted type 'double' of K&R function parameter
  is not compatible with the parameter type 'float' declared in a previous prototype
  [-Wknr-promoted-parameter]`, `N previous declaration is here`. Another one or another number:
  `conflicting types for 'f'`, and then the deprecation is given **twice** for another type, once
  for another number. `(int, ...)` is accepted. C11 6.7.6.3p15 calls the first incompatible.
- A later prototype: `W a function declaration without a prototype is deprecated ... is not
  supported in C23` at the definition and `N conflicting prototype is here`, also when it fits;
  the unpromoted type (`float`) is `conflicting types` here.

## 6. `__func__`

- `const char[N]`, an lvalue (`PredefinedExpr 'const char[2]' lvalue __func__ {StringLiteral
  'const char[2]' lvalue "f"}`). `__FUNCTION__` is the same; `__PRETTY_FUNCTION__` is the
  declaration: `void f(void)`, `int (*f(int, char *))(void)`, typedef names as written, no
  `static`, `int f()` for K&R as for `()`.
- They are keywords: `int __func__;` is `expected identifier or '('`.
- No string literals: `char q[] = __func__;` is `array initializer must be an initializer list or
  string literal`, `"a" __func__` is `expected ';' ...`. In the initializer of a `static` pointer
  it is a constant, `__func__[0]` folds as a string's element does.
- At file scope: `W predefined identifier is only valid inside function
  [-Wpredefined-identifier-outside-function]` and the empty string (`sizeof` 1), but
  `__PRETTY_FUNCTION__` is `"top level"` (10). **The parameter list of a definition is still
  outside the function** (`void f(int a[sizeof __func__]) { }` warns).
- In a structure declared inside a function it is that function's.

## 7. Expressions in a body

### 7.1 When a diagnostic comes: the queue of the function

Some warnings wait for the end of the function. They are given at the closing brace, after every
other diagnostic of the body, **in the order in which they arose**, then the warning of a missing
`return`; if the code is not reached they are dropped (part 4). `i << 40; i == 1;` gives the
comparison first, then the shift, then the shift's unused result. **After an error in the file
nothing is dropped, and the place is the same:** `i = i << 40; i = nope;` gives the undeclared
name, then the shift. Only an error up to the end of the function counts. Order at the closing
brace: labels without definition, jumps into a scope, the queue, missing `return` (not after an
error).

| waits, dropped where not reached | given at once, reached or not |
|---|---|
| `-Wshift-count-overflow`, `-Wshift-count-negative`, `-Wshift-negative-value`, `-Wdivision-by-zero`, `-Warray-bounds` of a subscript, `-Wconstant-conversion`, `-Wimplicit-const-int-float-conversion`, `-Wunused-value`: `expression result unused` and `left operand of comma operator`, `-Wunsequenced`, `-Wnull-dereference`, `-Wnonnull` of the attribute, `-Wtautological-constant-out-of-range-compare`, `-Wtautological-constant-compare` of a comparison | every error; `-Wunused-comparison`, `-Wunused-result`, `ignoring return value of function declared with pure attribute`, `-Wshift-overflow`, `-Winteger-overflow`, `-Wliteral-conversion`, `-Wbitfield-constant-conversion`, `-Wpointer-bool-conversion`, `-Wtautological-compare`, `-Wtautological-pointer-compare`, all of `-Wparentheses`, `-Wlogical-not-parentheses`, `-Wconstant-logical-operand`, `-Wxor-used-as-pow`, `-Wstring-plus-int`, `-Wstring-compare`, `-Wsizeof-...`, `-Wabsolute-value`, `-Wmemset-transposed-args`, `-Wempty-body`, `-Wswitch`, `-Wswitch-bool`, `-Wreturn-stack-address`, too small arrays and null for a parameter `[static N]`, all conversions of pointers |

So `expression result unused` waits and `equality comparison result unused` does not. The smallest
expression counts: `0 ? i << 40 : 0`, `0 && i << 40`, `1 || ...`, `if (0)`, `for (; 0; ...)`,
after `return`, `goto`, a `noreturn` call: dropped. What is not in the graph is never dropped: an
association of `_Generic` that is not chosen, `__builtin_choose_expr`. The initializer of a
`static` object waits as well.

Since part 2 has no reachability, I recommend the queue in part 2, with everything taken as
reached, and the filter in part 4: the order of the output is then right from the start.

### 7.2 Unused results (all on by default)

- Which: everything but calls, assignments, `++`, `--`, casts to `void`, `void` expressions, and
  reads of a `volatile` lvalue. **An atomic object does warn** (`ai;`). `&&` and `||` go by their
  right operand, `?:` if both branches are unused (then at the last one: `i ? wur() : 0` at the 0;
  `i ? f0() : 0` is silent), a comma by its right operand; `_Generic`, `__builtin_choose_expr`,
  parentheses and `__extension__` are looked through. `(int)f0();` warns, `f0();` does not. A cast
  to `void *`: `expression result unused; should this cast be to 'void'?`.
- Where: a binary operator (`i + j`: 3), the name of a member (`s.a`: 3), the `]` of a subscript
  (`arr[1]`: 6), the start of anything else, inside the parentheses (`(i)`: 2).
- Comparisons written without parentheses: `equality comparison result unused
  [-Wunused-comparison]` and the note `use '=' to turn this equality comparison into an
  assignment` (`!=`: `inequality`, `use '|='`; `<`: `relational`, no note; no note if the left
  side is not assignable). In parentheses it is the plain text at the operator.
- The left operand of a comma: `left operand of comma operator has no effect [-Wunused-value]`,
  wherever the comma stands (stage 1 has it).
- `W ignoring return value of function declared with 'warn_unused_result' attribute
  [-Wunused-result]`, at the call's start; also for a function whose result type has the
  attribute, through parentheses, a comma and any cast but the one to `void`; `i ? wur() : 0` and
  `wur() + 1` are `expression result unused`. The message of the attribute is not used. **`pure`
  and `const` functions: `ignoring return value of function declared with const attribute
  [-Wunused-value]`, builtins included** (`abs(1);`, `__builtin_expect(i, 1);`), but not `strcmp`
  and `__builtin_strlen`.
- Every expression statement counts, and the first and third clause of `for`. The last statement
  of a statement expression counts only if that is a statement itself (`({ i; });`, not `(void)({
  i; });`).

### 7.3 Conditions

- `W using the result of an assignment as a condition without parentheses [-Wparentheses]` at the
  `=`, with two notes, for `if`, `while`, `do`, `for`, for `=` and `|=` only (`use '!='`), of any
  type; not for `switch`, `!`, `&&`, `?:`, a comma, `(i = j)`.
- `W equality comparison with extraneous parentheses [-Wparentheses-equality]` at the `==`, two
  notes, in the same four, only if the left side is an lvalue that can be assigned (`(1 == i)`,
  `(f0() == 1)`, `(ci == 1)` not), only for `==`.

### 7.4 Empty bodies `[-Wempty-body]`

At the `;`, with `N put the semicolon on a separate line to silence this warning`:

- `if (c) ;`: the `;` is on the line of the `)`, there is no `else`. Whatever follows.
- `switch (c) ;`: the same rule.
- `while (c) ;` and `for (...) ;`: the same line, and only if a statement **follows in the same
  block** that is a block `{ }` or begins at a greater column than the loop. So `while (i) ; j =
  1;` on one line warns.
- `do ;` and `else ;` never. Not if the `;` comes after a macro that expands to nothing, nor from
  a macro. Not for a loop under a label or as the body of an `if`.

### 7.5 `else` and `switch` over an enumeration

- `W add explicit braces to avoid dangling else [-Wdangling-else]` at the `else`, when the inner
  `if` is the body of an outer one that has no braces and **the outer one gets no `else` of its
  own**; through `while` and `for`, not through a label, `do` or `switch`. Not for `else if`
  chains.
- `-Wswitch` over an enumeration (`(e)`, `(i, e)`, `e = EA`, a cast to it, but not `e + 0`, `i ? e
  : e`):
  - without `default:`: `enumeration value 'EC' not handled in switch`, `values 'A' and 'B'`,
    `'A', 'B', and 'C'`, more than three: `5 enumeration values not handled in switch: 'TA', 'TB',
    'TC'...`, at the operand. Enumerators of one value count once, by the first name; those with
    `unavailable` or `deprecated` do not count;
  - always, `default:` or not: `case value not in enumerated type 'enum E'`, at the constant; with
    `flag_enum` combinations are in it;
  - none of both if a `case` has an error or a duplicate; without `case` or `default` for a
    constant operand the text of 1.2 instead;
  - given before `-Wempty-body` and before the unused results.

### 7.6 What is new here and what stage 1 has

`E;` in a body, `long x_ = (long)(E);` at file scope for Clang and for subc of today
(`cmake-build-debug`):

| E | flags or texts of `E;` in a body | of `long x_ = (long)(E);` at file scope | subc on the latter, against Clang |
|---|---|---|---|
| `i << 40` | `-Wshift-count-overflow`, `-Wunused-value` | `-Wshift-count-overflow`, `initializer element is not a compile-time constant` | same |
| `i << -1` | `-Wshift-count-negative`, `-Wunused-value` | `-Wshift-count-negative`, `initializer element is not a compile-time constant` | same |
| `i >> 32` | `-Wshift-count-overflow`, `-Wunused-value` | `-Wshift-count-overflow`, `initializer element is not a compile-time constant` | same |
| `-1 << 1` | `-Wshift-negative-value`, `-Wunused-value` | `-Wshift-negative-value` | same |
| `3 << 31` | `-Wshift-overflow`, `-Wunused-value` | `-Wshift-overflow` | same |
| `i / 0` | `-Wdivision-by-zero`, `-Wunused-value` | `-Wdivision-by-zero`, `initializer element is not a compile-time constant` | same |
| `i % 0` | `-Wdivision-by-zero`, `-Wunused-value` | `-Wdivision-by-zero`, `initializer element is not a compile-time constant` | same |
| `i /= 0` | `-Wdivision-by-zero` | `-Wdivision-by-zero`, `initializer element is not a compile-time constant` | same |
| `i <<= 40` | `-Wshift-count-overflow` | `-Wshift-count-overflow`, `initializer element is not a compile-time constant` | same |
| `arr[5]` | `-Wunused-value`, `-Warray-bounds` | `initializer element is not a compile-time constant` | same |
| `arr[-1]` | `-Wunused-value`, `-Warray-bounds` | `initializer element is not a compile-time constant` | same |
| `&arr[4]` | `-Wunused-value`, `-Warray-bounds` | — | same |
| `"abc"[5]` | `-Wunused-value`, `-Warray-bounds` | `initializer element is not a compile-time constant` | same |
| `c = 300` | `-Wconstant-conversion` | `-Wconstant-conversion`, `initializer element is not a compile-time constant` | same |
| `i = 5000000000` | `-Wconstant-conversion` | `-Wconstant-conversion`, `initializer element is not a compile-time constant` | same |
| `i = 1.5` | `-Wliteral-conversion` | `-Wliteral-conversion`, `initializer element is not a compile-time constant` | same |
| `b = 0.5` | `-Wliteral-conversion` | `-Wliteral-conversion`, `initializer element is not a compile-time constant` | same |
| `bf.m = 9` | `-Wbitfield-constant-conversion` | `-Wbitfield-constant-conversion`, `initializer element is not a compile-time constant` | same |
| `f1(5000000000)` | `-Wconstant-conversion` | `-Wconstant-conversion`, `initializer element is not a compile-time constant` | same |
| `c = i ? 300 : 1` | `-Wconstant-conversion` | `-Wconstant-conversion`, `initializer element is not a compile-time constant` | same |
| `fl = 16777217` | `-Wimplicit-const-int-float-conversion` | `-Wimplicit-const-int-float-conversion`, `initializer element is not a compile-time constant` | same |
| `2147483647 + 1` | `-Winteger-overflow`, `-Wunused-value` | `-Winteger-overflow` | same |
| `i == i` | `-Wtautological-compare`, `-Wunused-comparison` | `-Wtautological-compare`, `initializer element is not a compile-time constant` | −`self-comparison always evaluates to true` |
| `&i == 0` | `-Wtautological-pointer-compare`, `-Wunused-comparison` | `-Wtautological-pointer-compare` | same |
| `&i ? 1 : 2` | `-Wpointer-bool-conversion`, `-Wunused-value` | `-Wpointer-bool-conversion` | same |
| `!&i` | `-Wpointer-bool-conversion`, `-Wunused-value` | `-Wpointer-bool-conversion` | same |
| `b = &i` | `-Wpointer-bool-conversion` | `-Wpointer-bool-conversion`, `initializer element is not a compile-time constant` | same |
| `arr ? 1 : 2` | `-Wpointer-bool-conversion`, `-Wunused-value` | `-Wpointer-bool-conversion` | same |
| `c == 300` | `-Wunused-comparison`, `-Wtautological-constant-out-of-range-compare` | `-Wtautological-constant-out-of-range-compare`, `initializer element is not a compile-time constant` | −`result of comparison of constant 300 with expression of type 'char' is always false` |
| `i == 5000000000` | `-Wunused-comparison`, `-Wtautological-constant-out-of-range-compare` | `-Wtautological-constant-out-of-range-compare`, `initializer element is not a compile-time constant` | −`result of comparison of constant 5000000000 with expression of type 'int' is always false` |
| `b == 2` | `-Wunused-comparison`, `-Wtautological-constant-out-of-range-compare` | `-Wtautological-constant-out-of-range-compare`, `initializer element is not a compile-time constant` | −`result of comparison of constant 2 with expression of type '_Bool' is always false` |
| `1 < i < 3` | `-Wunused-comparison`, `-Wtautological-constant-out-of-range-compare` | `-Wtautological-constant-out-of-range-compare`, `initializer element is not a compile-time constant` | −`result of comparison of constant 3 with boolean expression is always true` |
| `!!i > 1` | `-Wunused-comparison`, `-Wtautological-constant-compare` | `-Wtautological-constant-compare`, `initializer element is not a compile-time constant` | −`result of comparison of constant 1 with boolean expression is always false` |
| `i = i++` | `-Wunsequenced` | `-Wunsequenced`, `initializer element is not a compile-time constant` | −`multiple unsequenced modifications to 'i'` |
| `i++ + i` | `-Wunused-value`, `-Wunsequenced` | `-Wunsequenced`, `initializer element is not a compile-time constant` | −`unsequenced modification and access to 'i'` |
| `g2(i++, i)` | `-Wunsequenced` | `-Wunsequenced`, `initializer element is not a compile-time constant` | −`unsequenced modification and access to 'i'` |
| `*(int *)0` | `-Wnull-dereference`, `-Wunused-value` | `-Wnull-dereference`, `initializer element is not a compile-time constant` | −`indirection of non-volatile null pointer will be deleted, not trap` |
| `nn(0)` | `-Wnonnull` | `-Wnonnull`, `operand of type 'void' where arithmetic or pointer type is required` | −`null passed to a callee that requires a non-null argument` |
| `"abc" + i` | `-Wstring-plus-int`, `-Wunused-value` | `-Wstring-plus-int`, `initializer element is not a compile-time constant` | same |
| `cp + 'a'` | `-Wstring-plus-char`, `-Wunused-value` | `-Wstring-plus-char`, `initializer element is not a compile-time constant` | same |
| `i && 5` | `-Wconstant-logical-operand`, `-Wunused-value` | `-Wconstant-logical-operand`, `initializer element is not a compile-time constant` | same |
| `2 ^ 8` | `-Wxor-used-as-pow`, `-Wunused-value` | `-Wxor-used-as-pow` | same |
| `!i == j` | `-Wlogical-not-parentheses`, `-Wunused-comparison` | `-Wlogical-not-parentheses`, `initializer element is not a compile-time constant` | same |
| `i & j == 0` | `-Wparentheses`, `-Wunused-value` | `-Wparentheses`, `initializer element is not a compile-time constant` | same |
| `i << 1 + 1` | `-Wshift-op-parentheses`, `-Wunused-value` | `-Wshift-op-parentheses`, `initializer element is not a compile-time constant` | same |
| `i && j \|\| k` | `-Wunused-value` | `initializer element is not a compile-time constant` | same |
| `(i, j)` | `-Wunused-value` | `-Wunused-value`, `initializer element is not a compile-time constant` | same |
| `sizeof(arr) / sizeof(p)` | `-Wsizeof-array-div`, `-Wunused-value` | `-Wsizeof-array-div` | −`expression does not compute the number of elements in this array; element type is 'int', not 'int *'` |
| `sizeof(arr + 1)` | `-Wsizeof-array-decay`, `-Wunused-value` | `-Wsizeof-array-decay` | same |
| `sizeof(i++)` | `-Wunevaluated-expression`, `-Wunused-value` | `-Wunevaluated-expression` | same |
| `"a" == cp` | `-Wstring-compare`, `-Wunused-comparison` | `-Wstring-compare`, `initializer element is not a compile-time constant` | −`result of comparison against a string literal is unspecified (use an explicit string comparison function instead)` |
| `f0 == 0` | `-Wtautological-pointer-compare`, `-Wunused-comparison` | `-Wtautological-pointer-compare` | same |
| `p == j` | `-Wpointer-integer-compare`, `-Wunused-comparison` | `-Wpointer-integer-compare`, `initializer element is not a compile-time constant` | same |
| `p == cp` | `-Wcompare-distinct-pointer-types`, `-Wunused-comparison` | `-Wcompare-distinct-pointer-types`, `initializer element is not a compile-time constant` | same |
| `p < 0` | `-Wpedantic`, `-Wunused-comparison` | `-Wpedantic`, `initializer element is not a compile-time constant` | same |
| `p = cp` | `-Wincompatible-pointer-types` | `-Wincompatible-pointer-types`, `initializer element is not a compile-time constant` | same |
| `i = p` | `-Wint-conversion` | `-Wint-conversion`, `initializer element is not a compile-time constant` | same |
| `(int *)i` | `-Wint-to-pointer-cast`, `-Wunused-value` | `-Wint-to-pointer-cast`, `initializer element is not a compile-time constant` | same |
| `(char)p` | `-Wpointer-to-int-cast`, `-Wunused-value` | `-Wpointer-to-int-cast`, `initializer element is not a compile-time constant` | same |
| `abs(l)` | `-Wabsolute-value`, `-Wunused-value` | `-Wabsolute-value`, `initializer element is not a compile-time constant` | −`absolute value function 'abs' given an argument of type 'long' but has parameter of type 'int' which may cause truncation of value` |
| `__builtin_abs(l)` | `-Wabsolute-value`, `-Wunused-value` | `-Wabsolute-value`, `initializer element is not a compile-time constant` | −`absolute value function '__builtin_abs' given an argument of type 'long' but has parameter of type 'int' which may cause truncation of value` |
| `__builtin_fabs(i)` | `-Wabsolute-value`, `-Wunused-value` | `-Wabsolute-value`, `initializer element is not a compile-time constant` | −`using floating point absolute value function '__builtin_fabs' when argument is of integer type` |
| `memset(p, 0, sizeof p)` | `-Wsizeof-pointer-memaccess` | `-Wsizeof-pointer-memaccess`, `initializer element is not a compile-time constant` | −`'memset' call operates on objects of type 'int' while the size is based on a different type 'int *'` |
| `memset(p, sizeof p, 0)` | `-Wmemset-transposed-args` | `-Wmemset-transposed-args`, `initializer element is not a compile-time constant` | −`'size' argument to memset is '0'; did you mean to transpose the last two arguments?` |
| `two == arr` | `-Wtautological-compare`, `-Wunused-comparison` | `-Wtautological-compare` | −`array comparison always evaluates to false` |
| `p - p` | `-Wunused-value` | `initializer element is not a compile-time constant` | same |
| `i =- 1` | `use of unary operator that may be intended as compound assignment (-=)` | `use of unary operator that may be intended as compound assignment (-=)`, `initializer element is not a compile-time constant` | same |
| `g3(two)` | `-Warray-bounds` | `-Warray-bounds`, `operand of type 'void' where arithmetic or pointer type is required` | −`array argument is too small; contains 2 elements, callee requires at least 3` |
| `(i = j) ? 1 : 2` | `-Wunused-value` | `initializer element is not a compile-time constant` | same |
| `(i == j) ? 1 : 2` | `-Wunused-value` | `initializer element is not a compile-time constant` | same |
| `i = j ? 1 : 2` | — | `initializer element is not a compile-time constant` | same |
| `i ? wur() : 0` | `-Wunused-value` | `initializer element is not a compile-time constant` | same |
| `(1, wur())` | `-Wunused-result`, `-Wunused-value` | `-Wunused-value`, `initializer element is not a compile-time constant` | same |
| `*vp` | `-Wvoid-ptr-dereference`, `-Wunused-value` | `-Wvoid-ptr-dereference`, `operand of type 'void' where arithmetic or pointer type is required` | same |
| `ci = 1` | `cannot assign to variable 'ci' with const-qualified type 'const int'` | `cannot assign to variable 'ci' with const-qualified type 'const int'` | same |
| `e = (enum F2 { ZZ })ZZ` | `-Wenum-conversion` | `-Wenum-conversion`, `initializer element is not a compile-time constant` | same |
| `f1(1, 2)` | `too many arguments to function call, expected 1, have 2` | `too many arguments to function call, expected 1, have 2` | same |
| `(int){ i }` | `-Wunused-value` | `initializer element is not a compile-time constant` | same |
| `({ 1; })` | `-Wgnu-statement-expression`, `-Wunused-value` | `-Wgnu-statement-expression`, `statement expression not allowed at file scope` | same |
| `&&L` | `-Wgnu-label-as-value`, `use of undeclared label 'L'`, `-Wunused-value` | `use of address-of-label extension outside of a function body` | −`use of address-of-label extension outside of a function body` +`expected expression` +`use of undeclared identifier 'L'` |
| `__func__[0]` | `-Wunused-value` | `-Wpredefined-identifier-outside-function` | same |
| `0 && i << 40` | `-Wunused-value` | `-Wshift-count-overflow` | same |
| `0 ? i / 0 : 1` | `-Wunused-value` | `-Wdivision-by-zero` | same |
| `_Generic(i, int: 1, long: i << 40)` | `-Wshift-count-overflow`, `-Wunused-value` | `-Wshift-count-overflow` | same |

Rows with a `−` are warnings Clang gives **by default, at file scope and in bodies, that subc does
not have at all**: self comparisons, comparisons that are always true, `-Wunsequenced`,
`-Wnull-dereference`, `-Wnonnull` of calls, `-Wsizeof-array-div`, `-Wstring-compare`,
`-Wabsolute-value`, `-Wsizeof-pointer-memaccess`, `-Wmemset-transposed-args`, too small `static`
arrays (the row `&&L` is part 5's). dz 01a29be4-9743 and 01a29be4-983c have the first ones and a
neighbour. `-Wunsequenced` is the largest: a walk over each full expression, on by default, hit by
real code (`i = i++`).

- **Array bounds** are silent for a read at file scope and given in a body. Rules: the index has a
  value (a `const` object's counts, `int cx = 5` not); one past the end is fine below `&`; `*(arr
  + 5)` is not checked; not evaluated: not checked; the last member of a structure, of any size,
  is not checked (`t.a[2]` for `int a[2]`), another member is; the note `array 'x' declared here`.
- Self assignment, `int x = x;`, unused and uninitialized objects: nothing by default, all forms.
- `const` objects of a block with a constant initializer have a value for the evaluator, as at
  file scope: `static int y = cx;` is allowed, `case cx:`, `: cx`, `_Static_assert(cx ...)` are
  `P`, `volatile const` ones are not. `__builtin_choose_expr(cx, ...)` is an error.
- Compound literals: automatic in a body, initializers of any kind; `static int *q = &(int){ 1 };`
  is `initializer element is not a compile-time constant` (at file scope it is fine), `static int
  x = (int){ 1 };` and `static struct S t = (struct S){ 1, 2 };` are accepted. **The tree shows no
  lifetime:** the node is the file scope's.
- `static void *y = &&L;` is a constant, before or after the label.

### 7.7 Pragmas in bodies

`#pragma pack` is no statement but is accepted anywhere one may begin, also between `if (i)` and
its body; inside an expression it ends the statement (`expected ';' after expression`); between a
label and the `}` it is `expected statement`. `#pragma STDC FP_CONTRACT` and `FENV_ACCESS` must
stand first in their block: else `E '#pragma fp_contract' can only appear at file scope or at the
start of a compound statement`. `#pragma unroll` before anything but a loop is an error. subc's
token stream drops these three without a check (`src/TokenStream.c`).

## 8. Limits

- Braces: 256 per kind of bracket, the function's own included; the 257th opener of the kind, `{`
  or `(`, is `F bracket nesting level exceeded maximum of 256` with its note, and nothing after it
  is reported. `{` and `(` are counted apart (255 `{` and then `((1))` pass).
- Statements without brackets have no limit and no message: 3,000 levels pass (5,000 of `if` and
  `else if`), 10,000 crash with a stack overflow, for `if`, `else if`, `while`, `for`, `do`,
  `switch` and labels on labels. The design's "3,000 levels of each" holds.
- **`case 1: case 2: ...` is a loop in Clang: 200,000 labels on one statement pass.** So do
  100,000 `case` with a statement each and 100,000 statements.

| input | result | diagnostics (`int after = "" * 1;` follows the function, its error is at 5:16) | time |
|---|---|---|---|
| 255 nested `{`, one per line | exit 1 | `515:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.0 s |
| 256 nested `{`, one per line | exit 1 | `258:1: fatal error: bracket nesting level exceeded maximum of 256`<br>`258:1: note: use -fbracket-depth=N to increase maximum nesting level` | 0.0 s |
| 257 nested `{`, one per line | exit 1 | `258:1: fatal error: bracket nesting level exceeded maximum of 256`<br>`258:1: note: use -fbracket-depth=N to increase maximum nesting level` | 0.0 s |
| 300 nested `{` on one line | exit 1 | `3:256: fatal error: bracket nesting level exceeded maximum of 256`<br>`3:256: note: use -fbracket-depth=N to increase maximum nesting level` | 0.0 s |
| 255 `{` then a statement with 1 `(` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.0 s |
| 255 `{` then 2 nested `(` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.0 s |
| 300 `(` in a statement | exit 1 | `3:261: fatal error: bracket nesting level exceeded maximum of 256`<br>`3:261: note: use -fbracket-depth=N to increase maximum nesting level` | 0.0 s |
| 500 × `if (i)` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.0 s |
| 1000 × `if (i)` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.0 s |
| 2000 × `if (i)` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.1 s |
| 3000 × `if (i)` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.1 s |
| 5000 × `if (i)` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.2 s |
| 10000 × `if (i)` | crash, exit -11 | — | 1.4 s |
| 20000 × `if (i)` | crash, exit -11 | — | 1.4 s |
| 50000 × `if (i)` | crash, exit -11 | — | 1.4 s |
| 1000 × `if (i) i = 1; else ` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.1 s |
| 3000 × `if (i) i = 1; else ` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.2 s |
| 5000 × `if (i) i = 1; else ` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.4 s |
| 10000 × `if (i) i = 1; else ` | crash, exit -11 | — | 1.6 s |
| 50000 × `if (i) i = 1; else ` | crash, exit -11 | — | 1.6 s |
| 1000 × `while (i)` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.0 s |
| 3000 × `while (i)` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.1 s |
| 10000 × `while (i)` | crash, exit -11 | — | 1.4 s |
| 50000 × `while (i)` | crash, exit -11 | — | 1.5 s |
| 3000 × `for (;;)` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.0 s |
| 10000 × `for (;;)` | crash, exit -11 | — | 1.1 s |
| 3000 × `do` … `while (i);` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.1 s |
| 10000 × `do` … `while (i);` | crash, exit -11 | — | 1.1 s |
| 3000 × `switch (i)` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.1 s |
| 10000 × `switch (i)` | crash, exit -11 | — | 1.5 s |
| 1000 labels on labels | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.0 s |
| 3000 labels on labels | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.0 s |
| 10000 labels on labels | crash, exit -11 | — | 1.1 s |
| 50000 labels on labels | crash, exit -11 | — | 1.1 s |
| 1000 × `case k:` on one statement | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.0 s |
| 10000 × `case k:` on one statement | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.0 s |
| 50000 × `case k:` on one statement | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.0 s |
| 200000 × `case k:` on one statement | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.1 s |
| 10000 × `case k: i = k; break;` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.0 s |
| 100000 × `case k: i = k; break;` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.3 s |
| 10000 × `case 1:`, all the same, one statement each | exit 1 | `3:29: error: duplicate case value '1'`<br>`3:19: note: previous case defined here`<br>`3:39: error: duplicate case value '1'`<br>`3:29: note: previous case defined here` … 39 lines | 0.0 s |
| 100000 statements `i = 1;` | exit 1 | `100005:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.2 s |
| 256 nested blocks of `if (i) {` | exit 1 | `3:2048: fatal error: bracket nesting level exceeded maximum of 256`<br>`3:2048: note: use -fbracket-depth=N to increase maximum nesting level` | 0.0 s |
| 255 nested `if (i) {` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.0 s |
| 2000 × `else if (i) { }` | exit 1 | `5:16: error: invalid operands to binary expression ('char[1]' and 'int')` | 0.1 s |
| 20000 × `else if (i) { }` | crash, exit -11 | — | 1.3 s |
| 25 errors | exit 1 | `3:3: error: expression is not assignable`<br>`4:3: error: expression is not assignable`<br>`5:3: error: expression is not assignable`<br>`6:3: error: expression is not assignable` … 20 lines | 0.0 s |

## 9. The trees

- An expression statement is its expression after the lvalue conversion: `i;` is `Imp 'int'
  <LValueToRValue>`, `s;` `Imp 'struct S' <LValueToRValue>`, `arr;` decays.
- `DeclStmt` holds the declarations of one declaration in order, a new tag first: `struct Q { int
  a; } x;` is `{RecordDecl, VarDecl}`, **`struct Q *x;` with a new `Q` too**. `int;` leaves
  nothing.
- `cinit` marks an initializer; a list `{ }` is InitListExpr, `array_filler` for the elements not
  written. An `extern` one shows its storage class.
- Attributes hang on the declaration; those of a statement make `AttributedStmt {Attr, Stmt}`;
  those after a label are not shown.
- `if` with `else` is marked `has_else`; JSON: `hasElse`, `isGNURange`, `targetLabelDeclId`,
  `declId`. No node says which `switch` a `case` belongs to, nor which loop a `break` leaves.
- `RecoveryExpr` has type `'_Bool'` or `'int'` where the statement makes it (1.1, 2.3).

`i = 1;`

```
BinaryOperator 'int' '='
  Ref 'int' lvalue Var 'i' 'int'
  IntegerLiteral 'int' 1
```

`;`

```
NullStmt
```

`{ }`

```
CompoundStmt
```

`if (i) i = 1;`

```
IfStmt
  Imp 'int' <LValueToRValue>
    Ref 'int' lvalue Var 'i' 'int'
  BinaryOperator 'int' '='
    Ref 'int' lvalue Var 'i' 'int'
    IntegerLiteral 'int' 1
```

`if (i) i = 1; else ;`

```
IfStmt has_else
  Imp 'int' <LValueToRValue>
    Ref 'int' lvalue Var 'i' 'int'
  BinaryOperator 'int' '='
    Ref 'int' lvalue Var 'i' 'int'
    IntegerLiteral 'int' 1
  NullStmt
```

`if (b) ; else if (d) ;`

```
IfStmt has_else
  Imp '_Bool' <LValueToRValue>
    Ref '_Bool' lvalue Var 'b' '_Bool'
  NullStmt
  IfStmt
    Imp 'double' <LValueToRValue>
      Ref 'double' lvalue Var 'd' 'double'
    NullStmt
```

`switch (c) { case 1: i = 1; break; case 2: case 3: ; default: ; }`

```
SwitchStmt
  Imp 'int' <IntegralCast>
    Imp 'char' <LValueToRValue>
      Ref 'char' lvalue Var 'c' 'char'
  CompoundStmt
    CaseStmt
      ConstantExpr 'int'
        IntegerLiteral 'int' 1
      BinaryOperator 'int' '='
        Ref 'int' lvalue Var 'i' 'int'
        IntegerLiteral 'int' 1
    BreakStmt
    CaseStmt
      ConstantExpr 'int'
        IntegerLiteral 'int' 2
      CaseStmt
        ConstantExpr 'int'
          IntegerLiteral 'int' 3
        NullStmt
    DefaultStmt
      NullStmt
```

`switch (l) { case 1: ; }`

```
SwitchStmt
  Imp 'long' <LValueToRValue>
    Ref 'long' lvalue Var 'l' 'long'
  CompoundStmt
    CaseStmt
      Imp 'long' <IntegralCast>
        ConstantExpr 'int'
          IntegerLiteral 'int' 1
      NullStmt
```

`switch (e) { case EA: ; }`

```
SwitchStmt
  Imp 'unsigned int' <IntegralCast>
    Imp 'enum E' <LValueToRValue>
      Ref 'enum E' lvalue Var 'e' 'enum E'
  CompoundStmt
    CaseStmt
      Imp 'unsigned int' <IntegralCast>
        ConstantExpr 'int'
          Ref 'int' EnumConstant 'EA' 'int'
      NullStmt
```

`switch (i) { case ci: ; }`

```
SwitchStmt
  Imp 'int' <LValueToRValue>
    Ref 'int' lvalue Var 'i' 'int'
  CompoundStmt
    CaseStmt
      ConstantExpr 'int'
        value: Int 1
        Imp 'int' <LValueToRValue>
          Ref 'const int' lvalue Var 'ci' 'const int'
      NullStmt
```

`switch (c) { case 'a': ; }`

```
SwitchStmt
  Imp 'int' <IntegralCast>
    Imp 'char' <LValueToRValue>
      Ref 'char' lvalue Var 'c' 'char'
  CompoundStmt
    CaseStmt
      ConstantExpr 'int'
        CharacterLiteral 'int' 97
      NullStmt
```

`switch (i) { case 1 ... 3: ; }`

```
SwitchStmt
  Imp 'int' <LValueToRValue>
    Ref 'int' lvalue Var 'i' 'int'
  CompoundStmt
    CaseStmt gnu_range
      ConstantExpr 'int'
        IntegerLiteral 'int' 1
      ConstantExpr 'int'
        IntegerLiteral 'int' 3
      NullStmt
```

`while (p) continue;`

```
WhileStmt
  Imp 'int *' <LValueToRValue>
    Ref 'int *' lvalue Var 'p' 'int *'
  ContinueStmt
```

`do i++; while (i);`

```
DoStmt
  UnaryOperator 'int' postfix '++'
    Ref 'int' lvalue Var 'i' 'int'
  Imp 'int' <LValueToRValue>
    Ref 'int' lvalue Var 'i' 'int'
```

`for (int x = 0; x < 3; x++) ;`

```
ForStmt
  DeclStmt
    VarDecl used x 'int' cinit
      IntegerLiteral 'int' 0
  <<<NULL>>>
  BinaryOperator 'int' '<'
    Imp 'int' <LValueToRValue>
      Ref 'int' lvalue Var 'x' 'int'
    IntegerLiteral 'int' 3
  UnaryOperator 'int' postfix '++'
    Ref 'int' lvalue Var 'x' 'int'
  NullStmt
```

`for (;;) break;`

```
ForStmt
  <<<NULL>>>
  <<<NULL>>>
  <<<NULL>>>
  <<<NULL>>>
  BreakStmt
```

`for (i = 0; ; ) ;`

```
ForStmt
  BinaryOperator 'int' '='
    Ref 'int' lvalue Var 'i' 'int'
    IntegerLiteral 'int' 0
  <<<NULL>>>
  <<<NULL>>>
  <<<NULL>>>
  NullStmt
```

`for (; i; ) ;`

```
ForStmt
  <<<NULL>>>
  <<<NULL>>>
  Imp 'int' <LValueToRValue>
    Ref 'int' lvalue Var 'i' 'int'
  <<<NULL>>>
  NullStmt
```

`for (; ; i++) ;`

```
ForStmt
  <<<NULL>>>
  <<<NULL>>>
  <<<NULL>>>
  UnaryOperator 'int' postfix '++'
    Ref 'int' lvalue Var 'i' 'int'
  NullStmt
```

`L: i = 1; goto L;`

```
LabelStmt 'L'
  BinaryOperator 'int' '='
    Ref 'int' lvalue Var 'i' 'int'
    IntegerLiteral 'int' 1
GotoStmt 'L'
```

`L: M: ;`

```
LabelStmt 'L'
  LabelStmt 'M'
    NullStmt
```

`{ L: }`

```
CompoundStmt
  LabelStmt 'L'
    NullStmt
```

`L: int x;`

```
LabelStmt 'L'
  DeclStmt
    VarDecl x 'int'
```

`{ switch (i) { case 1: } }`

```
CompoundStmt
  SwitchStmt
    Imp 'int' <LValueToRValue>
      Ref 'int' lvalue Var 'i' 'int'
    CompoundStmt
      CaseStmt
        ConstantExpr 'int'
          IntegerLiteral 'int' 1
        NullStmt
```

`return;`

```
ReturnStmt
```

`(void)i;`

```
CStyleCastExpr 'void' <ToVoid>
  Imp 'int' <LValueToRValue> part_of_explicit_cast
    Ref 'int' lvalue Var 'i' 'int'
```

`int x;`

```
DeclStmt
  VarDecl x 'int'
```

`int x = 1, *y = &x;`

```
DeclStmt
  VarDecl used x 'int' cinit
    IntegerLiteral 'int' 1
  VarDecl y 'int *' cinit
    UnaryOperator 'int *' prefix '&' cannot overflow
      Ref 'int' lvalue Var 'x' 'int'
```

`struct Q { int a; } x;`

```
DeclStmt
  RecordDecl struct Q definition
    FieldDecl a 'int'
  VarDecl x 'struct Q'
```

`struct Q { int a; };`

```
DeclStmt
  RecordDecl struct Q definition
    FieldDecl a 'int'
```

`struct Q *x;`

```
DeclStmt
  RecordDecl struct Q
  VarDecl x 'struct Q *'
```

`enum { A1 = 1 } x = A1;`

```
DeclStmt
  EnumDecl
    EnumConstantDecl referenced A1 'int'
      ConstantExpr 'int'
        value: Int 1
        IntegerLiteral 'int' 1
  VarDecl x 'enum (unnamed enum at t.c:3:1)':'enum (unnamed at t.c:3:1)' cinit
    Imp 'enum (unnamed enum at t.c:3:1)':'enum (unnamed at t.c:3:1)' <IntegralCast>
      Ref 'int' EnumConstant 'A1' 'int'
```

`typedef int T; T x;`

```
DeclStmt
  TypedefDecl referenced T 'int'
    BuiltinType 'int'
DeclStmt
  VarDecl x 'T':'int'
```

`typedef struct { int a; } T;`

```
DeclStmt
  RecordDecl struct definition
    FieldDecl a 'int'
  TypedefDecl T 'struct T':'T'
    ElaboratedType 'struct T' sugar
      RecordType 'T'
        Record ''
```

`extern int x;`

```
DeclStmt
  VarDecl x 'int' extern
```

`extern int i;`

```
DeclStmt
  VarDecl i 'int' extern
```

`static int x = 1;`

```
DeclStmt
  VarDecl x 'int' static cinit
    IntegerLiteral 'int' 1
```

`static _Thread_local int x;`

```
DeclStmt
  VarDecl x 'int' static tls
```

`register int x;`

```
DeclStmt
  VarDecl x 'int' register
```

`int g(void);`

```
DeclStmt
  FunctionDecl g 'int (void)'
```

`_Static_assert(1, "a");`

```
DeclStmt
  StaticAssertDecl
    Imp '_Bool' <IntegralToBoolean>
      IntegerLiteral 'int' 1
    StringLiteral 'NULL TYPE' lvalue "a"
```

`int;`

```
```

`int x[i];`

```
DeclStmt
  VarDecl x 'int[i]'
```

`typedef int T[i];`

```
DeclStmt
  TypedefDecl T 'int[i]'
    VariableArrayType 'int[i]' variably_modified <col:14, col:16>
      BuiltinType 'int'
      Imp 'int' <LValueToRValue>
        Ref 'int' lvalue Var 'i' 'int'
```

`int (*x)[i];`

```
DeclStmt
  VarDecl x 'int (*)[i]'
```

`int x __attribute__((unused));`

```
DeclStmt
  VarDecl x 'int'
    UnusedAttr unused
```

`__attribute__((unused)) int x;`

```
DeclStmt
  VarDecl x 'int'
    UnusedAttr unused
```

`L: __attribute__((unused)) ;`

```
LabelStmt 'L'
  NullStmt
```

`switch (i) { case 1: i = 1; __attribute__((fallthrough)); default: ; }`

```
SwitchStmt
  Imp 'int' <LValueToRValue>
    Ref 'int' lvalue Var 'i' 'int'
  CompoundStmt
    CaseStmt
      ConstantExpr 'int'
        IntegerLiteral 'int' 1
      BinaryOperator 'int' '='
        Ref 'int' lvalue Var 'i' 'int'
        IntegerLiteral 'int' 1
    AttributedStmt
      FallThroughAttr
      NullStmt
    DefaultStmt
      NullStmt
```

`int x __attribute__((cleanup(clean)));`

```
DeclStmt
  VarDecl x 'int'
    CleanupAttr Function 'clean' 'void (int *)'
```

`int x = { 1 };`

```
DeclStmt
  VarDecl x 'int' cinit
    InitListExpr 'int'
      IntegerLiteral 'int' 1
```

`int x[3] = { 1 };`

```
DeclStmt
  VarDecl x 'int[3]' cinit
    InitListExpr 'int[3]'
      array_filler: ImplicitValueInitExpr 'int'
      IntegerLiteral 'int' 1
```

`int x[] = { [2] = i, 1 };`

```
DeclStmt
  VarDecl x 'int[4]' cinit
    InitListExpr 'int[4]'
      array_filler: ImplicitValueInitExpr 'int'
      ImplicitValueInitExpr 'int'
      ImplicitValueInitExpr 'int'
      Imp 'int' <LValueToRValue>
        Ref 'int' lvalue Var 'i' 'int'
      IntegerLiteral 'int' 1
```

`struct S x = { .b = i };`

```
DeclStmt
  VarDecl x 'struct S' cinit
    InitListExpr 'struct S'
      ImplicitValueInitExpr 'int'
      Imp 'int' <LValueToRValue>
        Ref 'int' lvalue Var 'i' 'int'
```

`struct S x = s;`

```
DeclStmt
  VarDecl x 'struct S' cinit
    Imp 'struct S' <LValueToRValue>
      Ref 'struct S' lvalue Var 's' 'struct S'
```

`struct S x = fs();`

```
DeclStmt
  VarDecl x 'struct S' cinit
    CallExpr 'struct S'
      Imp 'struct S (*)(void)' <FunctionToPointerDecay>
        Ref 'struct S (void)' Function 'fs' 'struct S (void)'
```

`struct S x = (struct S){ 1 };`

```
DeclStmt
  VarDecl x 'struct S' cinit
    Imp 'struct S' <LValueToRValue>
      CompoundLiteralExpr 'struct S' lvalue
        InitListExpr 'struct S'
          IntegerLiteral 'int' 1
          ImplicitValueInitExpr 'int'
```

`char x[] = "ab";`

```
DeclStmt
  VarDecl x 'char[3]' cinit
    StringLiteral 'char[3]' "ab"
```

`char x[4] = "ab";`

```
DeclStmt
  VarDecl x 'char[4]' cinit
    StringLiteral 'char[4]' "ab"
```

`p = (int[]){ i };`

```
BinaryOperator 'int *' '='
  Ref 'int *' lvalue Var 'p' 'int *'
  Imp 'int *' <ArrayToPointerDecay>
    CompoundLiteralExpr 'int[1]' lvalue
      InitListExpr 'int[1]'
        Imp 'int' <LValueToRValue>
          Ref 'int' lvalue Var 'i' 'int'
```

`p = &(int){ i };`

```
BinaryOperator 'int *' '='
  Ref 'int *' lvalue Var 'p' 'int *'
  UnaryOperator 'int *' prefix '&' cannot overflow
    CompoundLiteralExpr 'int' lvalue
      InitListExpr 'int'
        Imp 'int' <LValueToRValue>
          Ref 'int' lvalue Var 'i' 'int'
```

`const char *q = __func__;`

```
DeclStmt
  VarDecl q 'const char *' cinit
    Imp 'const char *' <ArrayToPointerDecay>
      PredefinedExpr 'const char[2]' lvalue __func__
        StringLiteral 'const char[2]' lvalue "f"
```

`i = sizeof __func__;`

```
BinaryOperator 'int' '='
  Ref 'int' lvalue Var 'i' 'int'
  Imp 'int' <IntegralCast>
    UnaryExprOrTypeTraitExpr 'unsigned long' sizeof
      PredefinedExpr 'const char[2]' lvalue __func__
        StringLiteral 'const char[2]' lvalue "f"
```

`i = sizeof(int[i]);`

```
BinaryOperator 'int' '='
  Ref 'int' lvalue Var 'i' 'int'
  Imp 'int' <IntegralCast>
    UnaryExprOrTypeTraitExpr 'unsigned long' sizeof 'int[i]'
      Imp 'int' <LValueToRValue>
        Ref 'int' lvalue Var 'i' 'int'
```

`undeclared1();`  (reported as undeclared)

```
CallExpr 'int'
  Imp 'int (*)()' <FunctionToPointerDecay>
    Ref 'int ()' Function 'undeclared1' 'int ()'
```

`_Bool x = i;`

```
DeclStmt
  VarDecl x '_Bool' cinit
    Imp '_Bool' <IntegralToBoolean>
      Imp 'int' <LValueToRValue>
        Ref 'int' lvalue Var 'i' 'int'
```

`if (i = j) ;`

```
IfStmt
  BinaryOperator 'int' '='
    Ref 'int' lvalue Var 'i' 'int'
    Imp 'int' <LValueToRValue>
      Ref 'int' lvalue Var 'j' 'int'
  NullStmt
```

`if (i && p) ;`

```
IfStmt
  BinaryOperator 'int' '&&'
    Imp 'int' <LValueToRValue>
      Ref 'int' lvalue Var 'i' 'int'
    Imp 'int *' <LValueToRValue>
      Ref 'int *' lvalue Var 'p' 'int *'
  NullStmt
```

`while (!p) ;`

```
WhileStmt
  UnaryOperator 'int' prefix '!' cannot overflow
    Imp 'int *' <LValueToRValue>
      Ref 'int *' lvalue Var 'p' 'int *'
  NullStmt
```

`extern int g(int); g(1.5);`

```
DeclStmt
  FunctionDecl used g 'int (int)' extern
    ParmVarDecl 'int'
CallExpr 'int'
  Imp 'int (*)(int)' <FunctionToPointerDecay>
    Ref 'int (int)' Function 'g' 'int (int)'
  Imp 'int' <FloatingToIntegral>
    FloatingLiteral 'double' 1.500000e+00
```

`i = p == 0;`

```
BinaryOperator 'int' '='
  Ref 'int' lvalue Var 'i' 'int'
  BinaryOperator 'int' '=='
    Imp 'int *' <LValueToRValue>
      Ref 'int *' lvalue Var 'p' 'int *'
    Imp 'int *' <NullToPointer>
      IntegerLiteral 'int' 0
```

`(void)0;`

```
CStyleCastExpr 'void' <ToVoid>
  IntegerLiteral 'int' 0
```

`_Atomic int x = 1; x++;`

```
DeclStmt
  VarDecl used x '_Atomic(int)' cinit
    Imp '_Atomic(int)' <NonAtomicToAtomic>
      IntegerLiteral 'int' 1
UnaryOperator 'int' postfix '++'
  Ref '_Atomic(int)' lvalue Var 'x' '_Atomic(int)'
```

`if (_Generic(i, int: 1)) ;`

```
IfStmt
  GenericSelectionExpr 'int'
    Imp 'int' <LValueToRValue>
      Ref 'int' lvalue Var 'i' 'int' non_odr_use_unevaluated
    BuiltinType 'int'
    case 'int' selected
      BuiltinType 'int'
      IntegerLiteral 'int' 1
  NullStmt
```

### Functions

`int f(int a, const char *b) { return a; }`

```
FunctionDecl f 'int (int, const char *)'
  ParmVarDecl used a 'int'
  ParmVarDecl b 'const char *'
  CompoundStmt
    ReturnStmt
      Imp 'int' <LValueToRValue>
        Ref 'int' lvalue ParmVar 'a' 'int'
```

`int f(a) float a; { return f(1); }`

```
FunctionDecl referenced f 'int (double)'
  ParmVarDecl a 'float'
  CompoundStmt
    ReturnStmt
      CallExpr 'int'
        Imp 'int (*)()' <FunctionToPointerDecay>
          Ref 'int ()' Function 'f' 'int (double)'
        Imp 'double' <IntegralToFloating>
          IntegerLiteral 'int' 1
```

`int f(a) float a; { return 1; } int g(void) { return f(1); }`

```
FunctionDecl used f 'int (double)'
  ParmVarDecl a 'float'
  CompoundStmt
    ReturnStmt
      IntegerLiteral 'int' 1
FunctionDecl g 'int (void)'
  CompoundStmt
    ReturnStmt
      CallExpr 'int'
        Imp 'int (*)()' <FunctionToPointerDecay>
          Ref 'int ()' Function 'f' 'int (double)'
        Imp 'double' <IntegralToFloating>
          IntegerLiteral 'int' 1
```

`int f(a) char a; { return a; } int g(void) { return f(1); }`

```
FunctionDecl used f 'int (int)'
  ParmVarDecl used a 'char'
  CompoundStmt
    ReturnStmt
      Imp 'int' <IntegralCast>
        Imp 'char' <LValueToRValue>
          Ref 'char' lvalue ParmVar 'a' 'char'
FunctionDecl g 'int (void)'
  CompoundStmt
    ReturnStmt
      CallExpr 'int'
        Imp 'int (*)()' <FunctionToPointerDecay>
          Ref 'int ()' Function 'f' 'int (int)'
        IntegerLiteral 'int' 1
```

`void f(int n, int a[n], int b[static 3]) { }`

```
FunctionDecl f 'void (int, int *, int *)'
  ParmVarDecl used n 'int'
  ParmVarDecl a 'int *'
  ParmVarDecl b 'int *'
  CompoundStmt
```

`static inline int f(void) { return 1; }`

```
FunctionDecl f 'int (void)' static inline
  CompoundStmt
    ReturnStmt
      IntegerLiteral 'int' 1
```

`int f(void); int f(void) { return 1; }`

```
FunctionDecl f 'int (void)'
FunctionDecl f 'int (void)'
  CompoundStmt
    ReturnStmt
      IntegerLiteral 'int' 1
```

`int f() { return 1; }`

```
FunctionDecl f 'int ()'
  CompoundStmt
    ReturnStmt
      IntegerLiteral 'int' 1
```

`_Noreturn void f(void) { for (;;) ; }`

```
FunctionDecl f 'void (void)'
  CompoundStmt
    ForStmt
      <<<NULL>>>
      <<<NULL>>>
      <<<NULL>>>
      <<<NULL>>>
      NullStmt
  C11NoReturnAttr
```

`__attribute__((noinline)) int f(void) { return 1; }`

```
FunctionDecl f 'int (void)'
  CompoundStmt
    ReturnStmt
      IntegerLiteral 'int' 1
  NoInlineAttr
```

`void f(int) { }`

```
FunctionDecl f 'void (int)'
  ParmVarDecl 'int'
  CompoundStmt
```

`void f(struct S { int a; } *x) { }`

```
FunctionDecl f 'void (struct S *)'
  ParmVarDecl x 'struct S *'
  CompoundStmt
```

`_Bool f(void) { return 2; }`

```
FunctionDecl f '_Bool (void)'
  CompoundStmt
    ReturnStmt
      Imp '_Bool' <IntegralToBoolean>
        IntegerLiteral 'int' 2
```

`const int f(void) { return 1; }`

```
FunctionDecl f 'const int (void)'
  CompoundStmt
    ReturnStmt
      IntegerLiteral 'int' 1
```

`int f(void) { return 1 = 2; }`

```
FunctionDecl f 'int (void)'
  CompoundStmt
    ReturnStmt
      RecoveryExpr '<dependent type>' contains-errors lvalue
        IntegerLiteral 'int' 1
        IntegerLiteral 'int' 2
```

`void f(void) { if (1 = 2) ; }`

```
FunctionDecl f 'void (void)'
  CompoundStmt
    IfStmt
      RecoveryExpr '<dependent type>' contains-errors lvalue
        IntegerLiteral 'int' 1
        IntegerLiteral 'int' 2
      NullStmt
```

`int nope_a[nope]; void f(void) { nope_a; }`

```
VarDecl referenced invalid nope_a 'int'
FunctionDecl f 'void (void)'
  CompoundStmt
    Imp '<dependent type>' contains-errors <LValueToRValue>
      RecoveryExpr '<dependent type>' contains-errors lvalue
        Ref 'int' lvalue Var 'nope_a' 'int'
```

### JSON: the keys of each node

| node | keys beside `id`, `kind`, `range`, `loc`, `inner` (an example of each value) |
|---|---|
| `AttributedStmt` | — |
| `BinaryOperator` | `type`: `{"qualType": "int"}`, `valueCategory`: `"prvalue"`, `opcode`: `"="` |
| `BreakStmt` | — |
| `BuiltinType` | `type`: `{"qualType": "int"}` |
| `CStyleCastExpr` | `type`: `{"qualType": "void"}`, `valueCategory`: `"prvalue"`, `castKind`: `"ToVoid"` |
| `CallExpr` | `type`: `{"qualType": "struct S"}`, `valueCategory`: `"prvalue"` |
| `CaseStmt` | `isGNURange`: `true` |
| `CharacterLiteral` | `type`: `{"qualType": "int"}`, `valueCategory`: `"prvalue"`, `value`: `97` |
| `CleanupAttr` | `cleanup_function`: `{"id": "0x...", "kind": "FunctionDecl", "name": "cl` |
| `CompoundLiteralExpr` | `type`: `{"qualType": "struct S"}`, `valueCategory`: `"lvalue"` |
| `CompoundStmt` | — |
| `ConstantExpr` | `type`: `{"qualType": "int"}`, `valueCategory`: `"prvalue"`, `value`: `"1"` |
| `ContinueStmt` | — |
| `DeclRefExpr` | `type`: `{"qualType": "int"}`, `valueCategory`: `"lvalue"`, `referencedDecl`: `{"id": "0x...", "kind": "VarDecl", "name": "i", "ty`, `nonOdrUseReason`: `"unevaluated"` |
| `DeclStmt` | — |
| `DefaultStmt` | — |
| `DoStmt` | — |
| `ElaboratedType` | `type`: `{"qualType": "struct T"}`, `ownedTagDecl`: `{"id": "0x...", "kind": "RecordDecl", "name": ""}` |
| `EnumConstantDecl` | `isReferenced`: `true`, `name`: `"A1"`, `type`: `{"qualType": "int"}` |
| `EnumDecl` | — |
| `FallThroughAttr` | — |
| `FieldDecl` | `name`: `"a"`, `type`: `{"qualType": "int"}` |
| `FloatingLiteral` | `type`: `{"qualType": "double"}`, `valueCategory`: `"prvalue"`, `value`: `"1.5"` |
| `ForStmt` | — |
| `FunctionDecl` | `name`: `"f"`, `mangledName`: `"f"`, `type`: `{"qualType": "void (int)"}`, `parentDeclContextId`: `"0x..."`, `isInvalid`: `true`, `isUsed`: `true`, `storageClass`: `"extern"` |
| `GenericSelectionExpr` | `type`: `{"qualType": "int"}`, `valueCategory`: `"prvalue"` |
| `GotoStmt` | `targetLabelDeclId`: `"0x..."` |
| `IfStmt` | `hasElse`: `true` |
| `ImplicitCastExpr` | `type`: `{"qualType": "int"}`, `valueCategory`: `"prvalue"`, `castKind`: `"LValueToRValue"`, `isPartOfExplicitCast`: `true` |
| `ImplicitValueInitExpr` | `type`: `{"qualType": "int"}`, `valueCategory`: `"prvalue"` |
| `InitListExpr` | `type`: `{"qualType": "int"}`, `valueCategory`: `"prvalue"`, `array_filler`: `[{"id": "0x...", "kind": "ImplicitValueInitExpr", "` |
| `IntegerLiteral` | `type`: `{"qualType": "int"}`, `valueCategory`: `"prvalue"`, `value`: `"1"` |
| `LabelStmt` | `name`: `"L"`, `declId`: `"0x..."` |
| `NullStmt` | — |
| `ParmVarDecl` | `name`: `"n"`, `type`: `{"qualType": "int"}` |
| `PredefinedExpr` | `type`: `{"qualType": "const char[2]"}`, `valueCategory`: `"lvalue"`, `name`: `"__func__"` |
| `RecordDecl` | `name`: `"Q"`, `tagUsed`: `"struct"`, `completeDefinition`: `true` |
| `RecordType` | `type`: `{"qualType": "T"}`, `decl`: `{"id": "0x...", "kind": "RecordDecl", "name": ""}` |
| `RecoveryExpr` | `type`: `{"qualType": "<dependent type>"}`, `valueCategory`: `"lvalue"` |
| `ReturnStmt` | — |
| `StaticAssertDecl` | — |
| `StringLiteral` | `type`: `{"qualType": "NULL TYPE"}`, `valueCategory`: `"lvalue"`, `value`: `"\"a\""` |
| `SwitchStmt` | — |
| `TypedefDecl` | `isReferenced`: `true`, `name`: `"T"`, `type`: `{"qualType": "int"}` |
| `UnaryExprOrTypeTraitExpr` | `type`: `{"qualType": "unsigned long"}`, `valueCategory`: `"prvalue"`, `name`: `"sizeof"`, `argType`: `{"qualType": "int[i]"}` |
| `UnaryOperator` | `type`: `{"qualType": "int"}`, `valueCategory`: `"prvalue"`, `isPostfix`: `true`, `opcode`: `"++"`, `canOverflow`: `false` |
| `UnusedAttr` | — |
| `VarDecl` | `isUsed`: `true`, `name`: `"x"`, `type`: `{"qualType": "int"}`, `init`: `"c"`, `parentDeclContextId`: `"0x..."`, `mangledName`: `"x"`, `storageClass`: `"extern"`, `previousDecl`: `"0x..."`, `tls`: `"static"` |
| `VariableArrayType` | `type`: `{"qualType": "int[i]"}`, `isVariablyModified`: `true` |
| `WhileStmt` | — |

## 10. What the corpus uses

The 117 `.c` files of `src/`, each as the text `subc -E` gives of it (that is what subc parses),
read by Clang: 2,534 bodies.

- **Nothing in them needs part 5:** no assembly, no statement expression, no label as a value, no
  `case` range, no variable length array, no attribute on a statement, no `extern` or function
  declared in a block, no K&R definition.
- That is so because subc defines no `__GNUC__` on Linux: with GCC's macros (`clang -std=gnu11`)
  glibc's `assert` is a statement expression, 1,027 of them. **On macOS subc says it is GCC
  4.2.1:** which forms the headers there choose is not measured here and must be, before part 2 is
  said to parse subc's own sources on the Mac.
- First: `if`, `return`, declarations with initializers, `case` on `case`, `for` with a
  declaration, `break`, `continue`, `while`, `switch`. Rare but there: 24 `goto` and 6 labels, 21
  `do`, 31 `static` objects, 3 local typedefs of structures, 1 local enumeration, 1 null
  statement, `__func__` (by `assert`), 6 `va_arg`, 2 atomic builtins. The deepest block is 7, the
  largest `switch` has 97 `case` (`PPLex_next`).
- The system headers give six bodies: `__bswap_16/32/64` and `__uint16/32/64_identity`, a `return`
  each, with casts and shifts.

| kind | `src/` | `external/` | system headers | |
|---|---|---|---|---|
| ImplicitCastExpr | 97787 | 19 | 28 | — |
| DeclRefExpr | 65145 | 22 | 17 | — |
| MemberExpr | 20858 | 0 | 0 | — |
| BinaryOperator | 17539 | 8 | 39 | — |
| CallExpr | 13629 | 0 | 0 | — |
| IntegerLiteral | 10686 | 263 | 28 | — |
| UnaryOperator | 7577 | 1 | 0 | — |
| ParenExpr | 6437 | 6 | 46 | — |
| on function: ParmVarDecl | 6199 | 3 | 6 | — |
| StringLiteral | 6102 | 0 | 0 | — |
| CompoundStmt | 5767 | 2 | 6 | — |
| VarDecl | 5168 | 4 | 0 | — |
| VarDecl automatic | 5137 | 3 | 0 | — |
| DeclStmt | 4963 | 4 | 0 | — |
| IfStmt | 4698 | 0 | 0 | — |
| ReturnStmt | 4394 | 1 | 6 | — |
| VarDecl automatic with initializer | 4313 | 3 | 0 | — |
| CStyleCastExpr | 3427 | 2 | 1 | — |
| ConditionalOperator | 2104 | 0 | 0 | — |
| ConstantExpr | 1824 | 0 | 0 | — |
| CaseStmt | 1823 | 0 | 0 | — |
| ArraySubscriptExpr | 1515 | 2 | 0 | — |
| PredefinedExpr | 1023 | 0 | 0 | — |
| CharacterLiteral | 892 | 0 | 0 | — |
| VarDecl automatic without initializer | 824 | 0 | 0 | — |
| UnaryExprOrTypeTraitExpr | 817 | 0 | 0 | — |
| IfStmt with else | 775 | 0 | 0 | — |
| BreakStmt | 693 | 0 | 0 | — |
| ReturnStmt without a value | 650 | 0 | 0 | — |
| InitListExpr | 571 | 1 | 0 | — |
| ForStmt | 543 | 1 | 0 | — |
| case or default on a case | 533 | 0 | 0 | — |
| ImplicitValueInitExpr | 450 | 0 | 0 | — |
| ForStmt, first clause DeclStmt | 423 | 0 | 0 | — |
| IfStmt as else or body of IfStmt | 375 | 0 | 0 | — |
| ContinueStmt | 263 | 0 | 0 | — |
| CompoundLiteralExpr | 244 | 0 | 0 | — |
| SwitchStmt | 241 | 0 | 0 | — |
| VarDecl automatic, brace initializer | 239 | 0 | 0 | — |
| CompoundAssignOperator | 199 | 6 | 0 | — |
| DeclStmt of several declarations | 190 | 0 | 0 | — |
| WhileStmt | 179 | 0 | 0 | — |
| DefaultStmt | 172 | 0 | 0 | — |
| ForStmt, first clause absent | 109 | 1 | 0 | — |
| ForStmt without third clause | 108 | 0 | 0 | — |
| ForStmt without condition | 75 | 0 | 0 | — |
| on function: StrictFPAttr | 41 | 0 | 0 | — |
| VarDecl const object | 37 | 1 | 0 | — |
| VarDecl static | 31 | 1 | 0 | — |
| VarDecl static with initializer | 30 | 1 | 0 | — |
| GotoStmt | 24 | 0 | 0 | — |
| VarDecl static, brace initializer | 22 | 1 | 0 | — |
| DoStmt | 21 | 0 | 0 | — |
| ForStmt, first clause expression | 11 | 0 | 0 | `LiteralDecoder_escape`, `PPLex_scanIncludeName`, `PP_readExpandedHeaderName`, `appendExpandedTokens` |
| FieldDecl | 9 | 0 | 0 | `DiagRecorder_replay`, `Sema_checkIntOverflowInit`, `Sema_uncheckedInitList` |
| LabelStmt | 6 | 0 | 0 | `Sema_actOnOffsetOf`, `collectReplacementList`, `parseGeneric`, `parseOffsetOf` |
| VAArgExpr | 6 | 0 | 0 | `formatWithTypes` |
| RecordType | 3 | 0 | 0 | `DiagRecorder_replay`, `Sema_checkIntOverflowInit`, `Sema_uncheckedInitList` |
| TypedefDecl | 3 | 0 | 0 | `DiagRecorder_replay`, `Sema_checkIntOverflowInit`, `Sema_uncheckedInitList` |
| ElaboratedType | 3 | 0 | 0 | `DiagRecorder_replay`, `Sema_checkIntOverflowInit`, `Sema_uncheckedInitList` |
| FloatingLiteral | 3 | 0 | 0 | `hostDouble_from`, `hostFloat_from`, `hostLdouble_from` |
| RecordDecl | 3 | 0 | 0 | `DiagRecorder_replay`, `Sema_checkIntOverflowInit`, `Sema_uncheckedInitList` |
| AtomicExpr | 2 | 0 | 0 | `getCLocale` |
| OffsetOfExpr | 1 | 0 | 0 | `Expr_create` |
| NullStmt | 1 | 0 | 0 | `Parser_parseAttributes` |
| EnumConstantDecl | 1 | 0 | 0 | `ConstFloat_format` |
| VarDecl static without initializer | 1 | 0 | 0 | `getCLocale` |
| on function: C11NoReturnAttr | 1 | 0 | 0 | `sizeOverflow` |
| EnumDecl | 1 | 0 | 0 | `ConstFloat_format` |

## 11. Where Clang 18 breaks C11 or surprises

| what | C11 | Clang 18 |
|---|---|---|
| a declaration as the body of `if`, a loop, `switch` (1.5) | 6.8.4, 6.8.5 (syntax) | silent |
| `for (struct Q { int a; } q; ; )`, `for (int x, g(void); ; )` (1.3) | 6.8.5p3 "shall only declare identifiers for objects having storage class auto or register" | silent |
| `return` of a `void` expression in a `void` function (1.6) | 6.8.6.4p1 | `P` only |
| `int x[n] = { };` (4.1) | 6.7.9p3 "that is not a variable length array type" | `P` of the empty braces only |
| `static int x[cn];` and the other folded forms (4.1) | 6.7.6.2p2 "it shall not have a variable length array type" | `X` |
| label before a declaration, at the end of a block (1.4) | 6.8.1 (syntax) | `X` |
| parameter without a name in a definition (5.1) | 6.9.1p5 "shall include an identifier" | `X` |
| a `static` object used in an external `inline` function (5.1) | 6.7.4p3 | `P` |
| an enumerator of a K&R declaration list (5.2) | 6.2.1p4: block scope, to the end of the body | not visible |
| `q - q` of pointers to variable length arrays (4.2) | valid | a wrong warning |
| `return &(int){1};` (1.6) | | no warning |
| two `default`: error at the first, note at the second (1.2) | | |
| K&R parameters not declared: reported from the last to the first (5.2) | | |

(The C99 paragraphs of these are in `doc/c99-spec.md`: 6.8.5p3, 6.8.4.2p1-p3, 6.7.5.2p2, 6.7.8p3,
6.9.1p5-p6, 6.7.4p3, 6.2.1p4; the numbers above are C11's.)

## 12. What the design has wrong or leaves open

1. **"a missing `;` is reported and the statement goes on":** for expression statements. After
   `return`, `goto`, `break`, `continue` and `do`/`while` Clang skips to the next `;` or `}`,
   after a declaration past it, unless a declaration follows (2.1). Recommended: the table of 2.1
   and the one of 2.3 as the specification, in the place of the design's sentence.
2. **1.5 is not decided.** Recommended: `expected expression`, an error, as GCC 13 and Clang 23; a
   rule of the comparison is not needed, as only invalid code differs.
3. **The queue of 7.1 is not in the design as an order.** "Sema keeps each of these warnings" is
   part 4's; the place of the output is part 2's. Recommended: the queue in part 2, flushed at the
   closing brace, the filter in part 4; and the undeclared labels before it.
4. **"The function's type has no prototype":** the declaration's type in Clang's tree is the
   prototype of the promoted types, the reference's has none (5.2). Recommended: keep the type
   without a prototype and the promoted parameter types beside it; the dump and the comparison
   print them.
5. **`-Wundefined-internal`, `-Wundefined-inline`, `-Wstatic-local-in-inline`,
   `-Wstatic-in-inline`** belong to no part. Recommended: part 2 marks the use and its place (an
   evaluated reference), and gives the four (the last counts a reference in `sizeof` too).
6. **Undefined labels** are listed in part 4 and their resolution in part 2's tree. Recommended:
   both errors of labels in part 2, jumps in part 4.
7. **The statement warnings** are part 4's in the build order, "the plan lists them". They are 7.2
   to 7.5, `-Wswitch-bool`, `no case matching`, `overflow converting case value`,
   `-Wreturn-stack-address`, and `return` in a `noreturn` function. None but the unused results
   needs reachability. Recommended: leave them in part 4, but do not write tests in part 2 that
   expect silence.
8. **The expression warnings subc lacks (7.6)** are in no part; the design's non-goals name only
   the format strings and buffer sizes (`-Wmemset-transposed-args`; I would add `-Wabsolute-value`
   and `-Wsizeof-pointer-memaccess`). Recommended: part 4 takes the others, `-Wunsequenced` as a
   task of its own, or an issue names them. The finish line ("without a diagnostic other than
   Clang's") does not show what Clang says and subc does not.
9. **The tree of an erroneous statement:** a bad condition of `do`, a duplicate `case` or
   `default` and a condition of `for` that is nothing drop the whole statement in Clang. A code
   generator never sees it. Recommended: keep the statement with an error mark wherever that is
   simpler; no diagnostic depends on it.
10. **`-std`:** the rules of `main` differ between `-std=c11` and Clang's default. subc is C11, so
    `E 'main' must return 'int'`.
11. **Limits:** confirmed; and 200,000 `case` on one statement pass, which a list written as
    nested statements must take. The design's rule (no stack per level) covers it.
12. **Pragmas:** the design does not name them. `#pragma pack` must be taken where a statement may
    begin, also between `if (i)` and its body; the place of `FP_CONTRACT` is an error Clang gives
    and subc cannot, as it drops them (7.7). Recommended: `pack` in part 2, an issue for the
    other.
13. **macOS's `assert`** and the other macros of its headers under GCC 4.2.1's name: to be
    measured on the Mac (10).
14. **Not measured:** GCC's texts, the attributes of bodies one by one (the design leaves them to
    the plan), inputs over a megabyte, `-Wall`.

## Appendix A: every diagnostic seen

By Clang's name (found by its text in `DiagnosticSemaKinds.td` and its neighbours at tag
llvmorg-18.1.3). **Part** is my assignment. "exists" means that the longest fixed piece of the
text is in `src/` or in the tests: a search of text, not a test; a text subc builds from pieces is
not found (the conversions of `return`, for example, have their function and lack the variant).

### Part 2 (56)

| Clang's name | kind | example | flag | a row |
|---|---|---|---|---|
| `err_alias_is_definition` | E | `definition 'f' cannot also be an alias` |  | `int f(void) __attribute__((alias("g"))) { return 1; }` |
| `err_attribute_cleanup_func_arg_incompatible_type` | E | `'cleanup' function 'f1' parameter has type 'int' which is incompatible with type 'int *'` |  | `int x __attribute__((cleanup(f1)));` |
| `err_attribute_weak_static` | E | `weak declaration cannot have internal linkage` |  | `int x __attribute__((weak));` |
| `err_block_extern_cant_init` | E | `declaration of block scope identifier with linkage cannot have an initializer` |  | `extern int x = 1;` |
| `err_break_not_in_loop_or_switch` | E | `'break' statement not in loop or switch statement` |  | `break;` |
| `err_builtin_definition` | E | `definition of builtin function '__builtin_abs'` |  | `int __builtin_abs(int a) { return a; }` |
| `err_case_not_in_switch` | E | `'case' statement not in switch statement` |  | `L: case 1: ;` |
| `err_continue_not_in_loop` | E | `'continue' statement not in loop statement` |  | `continue;` |
| `err_decl_attribute_invalid_on_stmt` | E | `'unused' attribute cannot be applied to a statement` |  | `__attribute__((unused)); i = (1 = 2);` |
| `err_declaration_does_not_declare_param` | E | `declaration does not declare a parameter` |  | `int f(a) int; { return a; }` |
| `err_default_not_in_switch` | E | `'default' statement not in switch statement` |  | `default: ;` |
| `err_duplicate_case` | E | `duplicate case value '1'` |  | `switch (i) { case 1: ; case 1: ; }` |
| `err_duplicate_case_differing_expr` | E | `duplicate case value: '1' and 'EB' both equal '1'` |  | `switch (i) { case 1: ; case EB: ; }` |
| `err_expected_semi_after_expr` | E | `expected ';' after expression` |  | `L:: ;` |
| `err_expected_semi_after_stmt` | E | `expected ';' after goto statement` |  | `goto L` |
| `err_expected_semi_for` | E | `expected ';' in 'for' statement specifier` |  | `for (_Static_assert(1, ""); ; ) { }` |
| `err_expected_statement` | E | `expected statement` |  | `case 1: }` |
| `err_expected_while` | E | `expected 'while' in do/while loop` |  | `void f(void) { do ;` |
| `err_extern_non_extern` | E | `extern declaration of 'x' follows non-extern declaration` |  | `void f(void) { int x; extern int x; }` |
| `err_extraneous_rparen_in_condition` | E | `extraneous ')' after condition, expected a statement` |  | `if (i)) ;; i = (1 = 2);` |
| `err_function_definition_not_allowed` | E | `function definition is not allowed here` |  | `if (i) int g(void) { }` |
| `err_multiple_default_labels_defined` | E | `multiple default labels in one switch` |  | `switch (i) { default: ; default: ; }` |
| `err_no_matching_param` | E | `parameter named 'b' is missing` |  | `int f(a) int a, b; { return a; }` |
| `err_non_extern_extern` | E | `non-extern declaration of 'x' follows extern declaration` |  | `void f(void) { extern int x; int x; }` |
| `err_non_local_variable_decl_in_for` | E | `declaration of non-local variable in 'for' loop` |  | `for (static int x = 0; ; ) { }` |
| `err_non_variable_decl_in_for` | E | `non-variable declaration in 'for' loop` |  | `for (typedef int T; ; ) { }` |
| `err_redefinition_of_label` | E | `redefinition of label 'L'` |  | `L: ; L: ;` |
| `err_redefinition_variably_modified_typedef` | E | `redefinition of typedef for variably-modified type 'int[n]'` |  | `typedef int T[n]; typedef int T[n];` |
| `err_static_block_func` | E | `function declared in block scope cannot have 'static' storage class` |  | `static inline int g(void);` |
| `err_thread_non_global` | E | `'_Thread_local' variables must have global storage` |  | `_Thread_local int x;` |
| `err_typecheck_convert_incompatible` | E | `returning 'struct S' from a function with incompatible result type 'int'` |  | `return s;` |
| `err_typecheck_convert_incompatible_function_pointer` | D | `incompatible function pointer types returning 'void (void)' from a function with result type 'int (*)(void)'` | `-Wincompatible-function-pointer-types` | `int (*f(void))(void) { return fv; }` |
| `err_typecheck_convert_int_pointer` | D | `incompatible integer to pointer conversion returning 'int' from a function with result type 'int *'` | `-Wint-conversion` | `int * f(void) { return 1; }` |
| `err_typecheck_convert_pointer_int` | D | `incompatible pointer to integer conversion returning 'int *' from a function with result type 'int'; dereference with *` | `-Wint-conversion` | `return p;` |
| `err_typecheck_incomplete_array_needs_initializer` | E | `definition of variable with array type needs an explicit size or an initializer` |  | `static int x[];` |
| `err_typecheck_statement_requires_integer` | E | `statement requires expression of integer type ('double' invalid)` |  | `switch (d) { case 1: ; case 1: ; }` |
| `err_typecheck_statement_requires_scalar` | E | `statement requires expression of scalar type ('struct S' invalid)` |  | `if (s) ;` |
| `err_undeclared_label_use` | E | `use of undeclared label 'L'` |  | `goto L;` |
| `err_vla_decl_has_extern_linkage` | E | `variable length array declaration cannot have 'extern' linkage` |  | `extern int x[n];` |
| `err_vla_decl_has_static_storage` | E | `variable length array declaration cannot have 'static' storage duration` |  | `static int x[n];` |
| `err_vm_decl_has_extern_linkage` | E | `variably modified type declaration cannot have 'extern' linkage` |  | `typedef int T[cn]; extern T *x;` |
| `err_while_loop_outside_of_a_function` | E | `while loop outside of a function` |  | `while (i) ; void g(void) { 1 = 2; }` |
| `ext_return_has_expr` | D | `void function 'f' should not return a value` | `-Wreturn-type` | `void f(void) { int x; return &x; }` |
| `warn_attribute_wrong_decl_type_str` | E | `'section' attribute only applies to functions, global variables, Objective-C methods, and Objective-C properties` |  | `int x __attribute__((section("a")));` |
| `warn_return_missing_expr` | D | `non-void function 'f' should return a value` | `-Wreturn-type` | `return;` |
| `ext_c_label_end_of_compound_statement` | X | `label at end of compound statement is a C23 extension` | `-Wc23-extensions` | `L: }` |
| `ext_c_label_followed_by_declaration` | X | `label followed by a declaration is a C23 extension` | `-Wc23-extensions` | `if (i) L: int x;` |
| `ext_param_promoted_not_compatible_with_prototype` | X | `promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype` | `-Wknr-promoted-parameter` | `int f(float); int f(a) float a; { return a; }` |
| `ext_return_has_void_expr` | P | `void function 'f' should not return void expression` | `-Wpedantic` | `_Noreturn void f(void) { return fv(); }` |
| `ext_typecheck_convert_discards_qualifiers` | X | `returning 'const int *' from a function with result type 'int *' discards qualifiers` | `-Wincompatible-pointer-types-discards-qualifiers` | `int * f(void) { return &ci; }` |
| `ext_typecheck_convert_incompatible_pointer` | X | `incompatible pointer types returning 'char *' from a function with result type 'int *'` | `-Wincompatible-pointer-types` | `int * f(void) { return cp; }` |
| `warn_call_wrong_number_of_arguments` | W | `too many arguments in call to 'f'` |  | `void f() { } void g(void) { f(1); }` |
| `warn_sizeof_array_param` | W | `sizeof on array function parameter will return size of 'int *' instead of 'int[n]'` | `-Wsizeof-array-argument` | `void f(int n, int a[n]) { sizeof a; a++; }` |
| `note_duplicate_case_prev` | N | `previous case defined here` |  | `switch (i) { case 1: ; case 1: ; }` |
| `note_function_to_function_call` | N | `suffix with parentheses to turn this into a function call` |  | `if (f0 == 0) { }` |
| `note_include_header_or_declare` | N | `include the header <stdio.h> or explicitly provide a declaration for 'printf'` |  | `void f(void) { printf("x"); }` |

### Part 4 (35)

| Clang's name | kind | example | flag | a row |
|---|---|---|---|---|
| `err_fallthrough_attr_invalid_placement` | E | `fallthrough annotation does not directly precede switch label` |  | `void f(int i) { switch (i) { case 1: __attribute__((fallthrough)); i = 1; case 2: ; } }` |
| `err_fallthrough_attr_outside_switch` | E | `fallthrough annotation is outside switch statement` |  | `void f(void) { __attribute__((fallthrough)); }` |
| `err_goto_into_protected_scope` | E | `cannot jump from this goto statement to its label` |  | `goto L; int x[n]; L: ;` |
| `err_switch_into_protected_scope` | E | `cannot jump from switch statement to this case label` |  | `switch (i) { int x[n]; case 1: ; }` |
| `warn_bool_switch_condition` | W | `switch condition has boolean value` | `-Wswitch-bool` | `switch (b) { case 2: ; }` |
| `warn_case_value_overflow` | W | `overflow converting case value to switch condition type (4294967296 to 0)` | `-Wswitch` | `switch (i) { case 0x100000000: ; }` |
| `warn_condition_is_assignment` | W | `using the result of an assignment as a condition without parentheses` | `-Wparentheses` | `if (i = i++) { }` |
| `warn_dangling_else` | W | `add explicit braces to avoid dangling else` | `-Wdangling-else` | `if (i) if (j) ; else ;` |
| `warn_empty_for_body` | W | `for loop has empty body` | `-Wempty-body` | `for (struct Q { int a; } x; ; ) ; struct Q y;` |
| `warn_empty_if_body` | W | `if statement has empty body` | `-Wempty-body` | `if (s) ;` |
| `warn_empty_switch_body` | W | `switch statement has empty body` | `-Wempty-body` | `switch (i) ;` |
| `warn_empty_while_body` | W | `while loop has empty body` | `-Wempty-body` | `do ; ; while (i); i = (1 = 2);` |
| `warn_equality_with_extra_parens` | W | `equality comparison with extraneous parentheses` | `-Wparentheses-equality` | `if ((i == j)) { }` |
| `warn_falloff_nonvoid_function` | W | `non-void function does not return a value` | `-Wreturn-type` | `int f(void) { }` |
| `warn_falloff_noreturn_function` | W | `function declared 'noreturn' should not return` | `-Winvalid-noreturn` | `_Noreturn void f(void) { }` |
| `warn_maybe_falloff_nonvoid_function` | W | `non-void function does not return a value in all control paths` | `-Wreturn-type` | `int f(int a) { if (a) return 1; }` |
| `warn_missing_case` | W | `enumeration values 'N' and 'P' not handled in switch` | `-Wswitch` | `enum L { N = -1, P = 1 } x; switch (x) { case 5000000000: ; }` |
| `warn_missing_case_for_condition` | W | `no case matching constant switch condition '1'` |  | `switch (1) { }` |
| `warn_noreturn_function_has_return_expr` | W | `function 'f' declared 'noreturn' should not return` | `-Winvalid-noreturn` | `__attribute__((noreturn)) void f(void) { return; }` |
| `warn_not_in_enum` | W | `case value not in enumerated type 'enum L'` | `-Wswitch` | `enum L { N = -1, P = 1 } x; switch (x) { case 5000000000: ; }` |
| `warn_ret_stack_addr_ref` | W | `address of stack memory associated with local variable 'x' returned` | `-Wreturn-stack-address` | `int *f(void) { int x; return &x; }` |
| `warn_unused_call` | W | `ignoring return value of function declared with const attribute` | `-Wunused-result`, `-Wunused-value` | `__builtin_expect(!!(i = j), 1);` |
| `warn_unused_comparison` | W | `relational comparison result unused` | `-Wunused-comparison` | `for i = 0; i < 3; i++) { } i = (1 = 2);` |
| `warn_unused_expr` | W | `expression result unused` | `-Wunused-value` | `for (s; ; ) { }` |
| `warn_unused_voidptr` | W | `expression result unused; should this cast be to 'void'?` | `-Wunused-value` | `(void *)p;` |
| `note_condition_assign_silence` | N | `place parentheses around the assignment to silence this warning` |  | `if (i = i++) { }` |
| `note_condition_assign_to_comparison` | N | `use '==' to turn this assignment into an equality comparison` |  | `if (i = i++) { }` |
| `note_condition_or_assign_to_comparison` | N | `use '!=' to turn this compound assignment into an inequality comparison` |  | `if (i \|= 1) { }` |
| `note_empty_body_on_separate_line` | N | `put the semicolon on a separate line to silence this warning` |  | `if (s) ;` |
| `note_equality_comparison_silence` | N | `remove extraneous parentheses around the comparison to silence this warning` |  | `if ((i == j)) { }` |
| `note_equality_comparison_to_assign` | N | `use '=' to turn this equality comparison into an assignment` |  | `int w[n]; w == v;` |
| `note_inequality_comparison_to_or_assign` | N | `use '\|=' to turn this inequality comparison into an or-assignment` |  | `i != 1;` |
| `note_protected_by_cleanup` | N | `jump bypasses initialization of variable with __attribute__((cleanup))` |  | `void clean(int *); int f(int n) { goto L; __attribute__((cleanup(clean))) int x; L: return 1; }` |
| `note_protected_by_vla` | N | `jump bypasses initialization of variable length array` |  | `goto L; int x[n]; L: ;` |
| `note_protected_by_vla_typedef` | N | `jump bypasses initialization of VLA typedef` |  | `goto L; typedef int T[n]; L: ;` |

### Part 5 (11)

| Clang's name | kind | example | flag | a row |
|---|---|---|---|---|
| `err_asm_unknown_register_name` | E | `unknown register name 'nope' in asm` |  | `register int x __asm__("nope");` |
| `err_auto_var_requires_init` | E | `declaration of variable 'x' with deduced type '__auto_type' requires an initializer` |  | `__auto_type x;` |
| `err_indirect_goto_without_addrlabel` | E | `indirect goto in function with no address-of-label expressions` |  | `goto *p;` |
| `ext_gnu_address_of_label` | P | `use of GNU address-of-label extension` | `-Wgnu-label-as-value` | `void *f(void) { L: return &&L; }` |
| `ext_gnu_case_range` | P | `use of GNU case range extension` | `-Wgnu-case-range` | `switch (i) { case 1 ... 3: ; }` |
| `ext_gnu_indirect_goto` | P | `use of GNU indirect-goto extension` | `-Wgnu-label-as-value` | `goto *p;` |
| `warn_asm_label_on_auto_decl` | W | `ignored asm label 'eax' on automatic variable` |  | `int x __asm__("eax");` |
| `warn_case_empty_range` | W | `empty case range specified` |  | `switch (i) { case 3 ... 1: ; }` |
| `warn_ext_c23_attributes` | P | `[[]] attributes are a C23 extension` | `-Wc23-extensions` | `[[fallthrough]];` |
| `warn_function_attribute_ignored_in_stmt` | W | `attribute is ignored on this statement as it only applies to functions; use '[[clang::noinline]]' on statements` | `-Wignored-attributes` | `__attribute__((noinline)) f0();` |
| `warn_ret_addr_label` | W | `returning address of label, which is local` | `-Wreturn-stack-address` | `void *f(void) { L: return &&L; }` |

### No part of the design (12, points 5, 8 and 12) (28)

| Clang's name | kind | example | flag | a row |
|---|---|---|---|---|
| `err_pragma_file_or_compound_scope` | E | `'#pragma fp_contract' can only appear at file scope or at the start of a compound statement` |  | `i = 1; ⏎ #pragma STDC FP_CONTRACT OFF ⏎ i = 2;` |
| `err_pragma_loop_precedes_nonloop` | E | `expected a for, while, or do-while loop to follow '#pragma unroll'` |  | `#pragma unroll ⏎ i = 1;` |
| `ext_internal_in_extern_inline` | P | `static variable 'y' is used in an inline function with external linkage` | `-Wstatic-in-inline` | `static int y; inline int f(void) { return y; }` |
| `warn_abs_too_small` | W | `absolute value function '__builtin_abs' given an argument of type 'long' but has parameter of type 'int' which may cause truncation of value` | `-Wabsolute-value` | `i = __builtin_abs(l);` |
| `warn_comparison_always` | W | `array comparison always evaluates to false` | `-Wtautological-compare` | `int w[n]; w == v;` |
| `warn_division_sizeof_array` | W | `expression does not compute the number of elements in this array; element type is 'int', not 'int *'` | `-Wsizeof-array-div` | `i = sizeof(arr) / sizeof(p);` |
| `warn_indirection_through_null` | W | `indirection of non-volatile null pointer will be deleted, not trap` | `-Wnull-dereference` | `*(int *)0;` |
| `warn_null_arg` | W | `null passed to a callee that requires a non-null argument` | `-Wnonnull` | `void f(int a[static 3]); void g(void) { int x[2]; f(x); f(0); }` |
| `warn_sizeof_pointer_expr_memaccess` | W | `'memset' call operates on objects of type 'int' while the size is based on a different type 'int *'` | `-Wsizeof-pointer-memaccess` | `memset(p, 0, sizeof p);` |
| `warn_static_array_too_small` | W | `array argument is too small; contains 2 elements, callee requires at least 3` | `-Warray-bounds` | `void f(int a[static 3]); void g(void) { int x[2]; f(x); f(0); }` |
| `warn_static_local_in_extern_inline` | W | `non-constant static local variable in inline function may be different in different files` | `-Wstatic-local-in-inline` | `inline int f(void) { static int x; return x++; }` |
| `warn_stringcompare` | W | `result of comparison against a string literal is unspecified (use an explicit string comparison function instead)` | `-Wstring-compare` | `k = "a" == cp;` |
| `warn_sub_ptr_zero_size_types` | W | `subtraction of pointers to type 'int[n]' of zero size has undefined behavior` | `-Wpointer-arith` | `int (*q)[n]; i = q - q;` |
| `warn_suspicious_sizeof_memset` | W | `'size' argument to memset is '0'; did you mean to transpose the last two arguments?` | `-Wmemset-transposed-args` | `memset(p, sizeof p, 0);` |
| `warn_tautological_compare_value_range` | W | `result of comparison of constant 300 with expression of type 'char' is always false` | `-Wtautological-constant-compare`, `-Wtautological-constant-out-of-range-compare` | `k = c == 300;` |
| `warn_undefined_inline` | W | `inline function 'g' is not defined` | `-Wundefined-inline` | `inline void g(void); g();` |
| `warn_undefined_internal` | W | `function 'g' has internal linkage but is not defined` | `-Wundefined-internal` | `static int g(void); void f(void) { int g; { int g(void); g(); } }` |
| `warn_unsequenced_mod_mod` | W | `multiple unsequenced modifications to 'i'` | `-Wunsequenced` | `i++ + i++;` |
| `warn_unsequenced_mod_use` | W | `unsequenced modification and access to 'i'` | `-Wunsequenced` | `p[i] = i++;` |
| `warn_weak_identifier_undeclared` | W | `weak identifier 'nopew' never declared` |  | `#pragma weak nopew ⏎ i = 1;` |
| `warn_wrong_absolute_value_type` | W | `using floating point absolute value function '__builtin_fabs' when argument is of integer type` | `-Wabsolute-value` | `i = __builtin_fabs(i);` |
| `note_callee_static_array` | N | `callee declares array parameter as static here` |  | `void f(int a[static 3]); void g(void) { int x[2]; f(x); f(0); }` |
| `note_convert_inline_to_static` | N | `use 'static' to give inline function 'f' internal linkage` |  | `inline int f(void) { static int x; return x++; }` |
| `note_indirection_through_null` | N | `consider using __builtin_trap() or qualifying pointer with 'volatile'` |  | `*(int *)0;` |
| `note_replace_abs_function` | N | `use function '__builtin_labs' instead` |  | `i = __builtin_abs(l);` |
| `note_suspicious_sizeof_memset_silence` | N | `parenthesize the third argument to silence` |  | `memset(p, sizeof p, 0);` |
| `note_used_here` | N | `used here` |  | `static int g(void); void f(void) { int g; { int g(void); g(); } }` |
| `warn_sizeof_pointer_expr_memaccess_note` | N | `did you mean to dereference the argument to 'sizeof' (and multiply it by the number of elements)?` |  | `memset(p, 0, sizeof p);` |

### Stage 1 has the text (220)

| Clang's name | kind | example | flag | a row |
|---|---|---|---|---|
| (the lexer) | E | `invalid digit '8' in octal constant` |  | `i = 08;` |
| (the lexer) | E | `invalid preprocessing directive` |  | `# i = (1 = 2);` |
| (the lexer) | E | `unterminated /* comment` |  | `void f(void) { i = 1; /* x` |
| (the lexer) | E | `unterminated conditional directive` |  | `void f(void) { ⏎ #if 1 ⏎  i = 1; ⏎ } ⏎  void g(void) { 1 = 2; }` |
| `err_alignas_attribute_wrong_decl_type` | E | `'_Alignas' attribute cannot be applied to a variable with 'register' storage class` |  | `register _Alignas(16) int x;` |
| `err_alignas_underaligned` | E | `requested alignment is less than minimum alignment of 4 for type 'int'` |  | `_Alignas(1) int x;` |
| `err_alignment_not_power_of_two` | E | `requested alignment is not a power of 2` |  | `_Alignas(3) int x;` |
| `err_array_designator_too_large` | E | `array designator index (3) exceeds array bounds (3)` |  | `int x[cn] = { [cn] = 1 };` |
| `err_array_incomplete_or_sizeless_type` | E | `array has incomplete element type 'struct I'` |  | `struct I x[2];` |
| `err_array_init_not_init_list` | E | `array initializer must be an initializer list or wide string literal` |  | `int x[3] = arr;` |
| `err_array_size_non_int` | E | `size of array has non-integer type 'double'` |  | `int x[1.5];` |
| `err_array_star_in_function_definition` | E | `variable length array must be bound in function definition` |  | `void f(int n, int a[*]) { }` |
| `err_array_star_outside_prototype` | E | `star modifier used outside of function prototype` |  | `int x[*];` |
| `err_array_static_not_outermost` | E | `'static' used in non-outermost array type derivation` |  | `void f(int a[][static 3]) { }` |
| `err_array_static_outside_prototype` | E | `'static' used in array declarator outside of function prototype` |  | `int x[static 3];` |
| `err_array_too_large` | E | `array is too large (4611686018427387904 elements)` |  | `int x[4611686018427387904];` |
| `err_assoc_type_variably_modified` | E | `type 'int[n]' in generic association is a variably modified type` |  | `_Generic(v, int[n]: 1, default: 2);` |
| `err_blocks_disable` | E | `blocks support disabled - compile with -fblocks or pick a deployment target that supports them` |  | `^{ };` |
| `err_conflicting_types` | E | `conflicting types for 'g'` |  | `void f(void) { g(1); } int g(float a) { return 1; }` |
| `err_decl_negative_array_size` | E | `'x' declared as an array with a negative size` |  | `int x[-1];` |
| `err_duplicate_member` | E | `duplicate member 'a'` |  | `struct Q { int a; int a; };` |
| `err_ellipsis_first_param` | E | `ISO C requires a named parameter before '...'` |  | `void f(...) { }` |
| `err_expected` | E | `expected ')'` |  | `int x(, y = 1; i = 2 = 3;` |
| `err_expected_after` | E | `expected ':' after 'case'` |  | `switch (i) { case 1, 2: ; }` |
| `err_expected_either` | E | `expected identifier or '('` |  | `for (_Static_assert(1, ""); ; ) { }` |
| `err_expected_expression` | E | `expected expression` |  | `switch (i) { case 1, 2: ; }` |
| `err_expected_fn_body` | E | `expected function body after function declarator` |  | `void f(a` |
| `err_expected_lparen_after` | E | `expected '(' after 'do/while'` |  | `void f(void) { do ; while` |
| `err_expected_semi_after_static_assert` | E | `expected ';' after '_Static_assert'` |  | `_Static_assert(1, "") i = (1 = 2);` |
| `err_expected_semi_decl_list` | E, X | `expected ';' at end of declaration list` |  | `struct S { int a } x; i = 1 = 2;` |
| `err_expected_semi_declaration` | E | `expected ';' at end of declaration` |  | `int x int y; y = 1;` |
| `err_expected_unqualified_id` | E | `expected identifier` |  | `goto 1;` |
| `err_expr_not_ice` | E | `expression is not an integer constant expression` |  | `switch (i) { case j: ; }` |
| `err_extraneous_closing_brace` | E | `extraneous closing brace ('}')` |  | `L: }` |
| `err_extraneous_token_before_semi` | E | `extraneous ']' before ';'` |  | `i = 1]; i = (1 = 2);` |
| `err_field_declared_as_function` | E | `field 'f' declared as a function` |  | `struct Q { int f(void); };` |
| `err_field_incomplete_or_sizeless` | E | `field has incomplete type 'struct Q'` |  | `struct Q { int a; struct Q b; };` |
| `err_flexible_array_init` | E | `initialization of flexible array member is not allowed` |  | `struct { int a; int b[]; } x = { 1, { 2 } };` |
| `err_func_def_incomplete_result` | E | `incomplete result type 'struct I' in function definition` |  | `struct I f(void) { }` |
| `err_func_returning_array_function` | E | `function cannot return array type 'int[3]'` |  | `int x(void)[3];` |
| `err_function_declared_typedef` | E | `function definition declared 'typedef'` |  | `typedef int f(void) { return 1; }` |
| `err_ice_not_integral` | E | `integer constant expression must have integer type, not 'double'` |  | `switch (i) { case 1.0: ; }` |
| `err_ident_list_in_fn_declaration` | E | `a parameter list without types is only allowed in a function definition` |  | `int g(a);` |
| `err_illegal_decl_array_of_functions` | E | `'x' declared as array of functions of type 'int (void)'` |  | `int x[2](void);` |
| `err_illegal_initializer` | E | `illegal initializer (only variables can be initialized)` |  | `void f(void) = 1; void g(void) { 1 = 2; }` |
| `err_illegal_initializer_type` | E | `illegal initializer type 'int (void)'` |  | `(int(void)){ 1 };` |
| `err_init_element_not_constant` | E | `initializer element is not a compile-time constant` |  | `void f(void) { g(); } int x = g();` |
| `err_inline_main` | E | `'main' is not allowed to be declared inline` |  | `inline int main(void) { }` |
| `err_inline_non_function` | E | `'inline' can only appear on functions` |  | `for (inline int x; ; ) { }` |
| `err_invalid_decl_spec_combination` | E | `cannot combine with previous 'auto' declaration specifier` |  | `auto _Thread_local int x;` |
| `err_invalid_storage_class_in_func_decl` | E | `invalid storage class specifier in function declarator` |  | `int f(static int a) { return a; }` |
| `err_invalid_thread` | E | `'_Thread_local' is only allowed on variable declarations` |  | `_Thread_local int g(void);` |
| `err_invalid_token_after_toplevel_declarator` | E | `expected ';' after top level declarator` |  | `int f(int a) int` |
| `err_main_arg_wrong` | E | `first parameter of 'main' (argument count) must be of type 'int'` |  | `int main(float a) { }` |
| `err_main_returns_nonint` | E | `'main' must return 'int'` |  | `_Bool main(void) { return 1; }` |
| `err_main_surplus_args` | E | `too many parameters (4) for 'main': must be 0, 2, or 3` |  | `int main(int a, char **b, char **c, char **d) { }` |
| `err_missing_param` | E | `expected parameter declarator` |  | `int x(, y = 1; i = 2 = 3;` |
| `err_no_member` | E | `no member named 'a' in 'struct Q'` |  | `struct Q { int a; } x; { struct Q { int b; } y; y.b = 1; y.a; }` |
| `err_no_subobject_property_setting` | E | `expression is not assignable` |  | `if (i) int x = 1 = 2;` |
| `err_non_static_static` | E | `non-static declaration of 'x' follows static declaration` |  | `void f(void) { static int x; extern int x; }` |
| `err_non_thread_thread` | E | `non-thread-local declaration of 'x' follows thread-local declaration` |  | `void f(void) { extern _Thread_local int x; } int x;` |
| `err_noreturn_non_function` | E | `'_Noreturn' can only appear on functions` |  | `for (_Noreturn int x; ; ) { }` |
| `err_param_default_argument` | E | `C does not support default arguments` |  | `int x(, y = 1; i = 2 = 3;` |
| `err_param_redefinition` | E | `redefinition of parameter 'a'` |  | `void f(int a, int a) { }` |
| `err_param_with_void_type` | E | `argument may not have 'void' type` |  | `void f(void a) { }` |
| `err_redeclaration_different_type` | E | `redeclaration of 'x' with a different type: 'float' vs 'int'` |  | `int x; void f(void) { extern float x; }` |
| `err_redefinition` | E | `redefinition of 'x'` |  | `for (int x = 0, x = 1; ; ) { }` |
| `err_redefinition_different_kind` | E | `redefinition of 'g' as different kind of symbol` |  | `void f(void) { g(); } int g;` |
| `err_redefinition_different_type` | E | `redefinition of 'x' with a different type: 'float' vs 'int'` |  | `void f(void) { extern int x; } float x;` |
| `err_redefinition_different_typedef` | E | `typedef redefinition with different types ('float' vs 'int')` |  | `void f(void) { typedef int T; typedef float T; }` |
| `err_redefinition_of_enumerator` | E | `redefinition of enumerator 'Q1'` |  | `enum { Q1, Q1 };` |
| `err_sizeof_alignof_incomplete_or_sizeless_type` | E | `invalid application of 'sizeof' to an incomplete type 'int[]'` |  | `extern int x[]; void f(void) { extern int x[3]; sizeof x; } int y = sizeof x;` |
| `err_static_assert_expression_is_not_constant` | E | `static assertion expression is not an integral constant expression` |  | `_Static_assert(i, "a"); i = (1 = 2);` |
| `err_static_assert_failed` | E | `static assertion failed: a` |  | `if (i) _Static_assert(0, "a");` |
| `err_static_assert_requirement_failed` | E | `static assertion failed due to requirement '1 == 2': a` |  | `_Static_assert(1 == 2, "a");` |
| `err_static_non_static` | E | `static declaration of 'g' follows non-static declaration` |  | `void f(void) { g(); } static int g(void) { return 1; }` |
| `err_stmtexpr_file_scope` | E | `statement expression not allowed at file scope` |  | `void f(int n, int a[({ n; })]) { }` |
| `err_typecheck_address_of` | E | `address of register variable requested` |  | `int *f(void) { register int x; return &x; }` |
| `err_typecheck_array_not_modifiable_lvalue` | E | `array type 'int[n]' is not assignable` |  | `v = 0;` |
| `err_typecheck_assign_const` | E | `cannot assign to variable 'a' with const-qualified type 'int *const'` |  | `void f(int a[const]) { a++; }` |
| `err_typecheck_call_not_function` | E | `called object type 'int' is not a function or function pointer` |  | `void f(void) { int g; g(); }` |
| `err_typecheck_call_too_few_args` | E | `too few arguments to function call, expected 1, have 0` |  | `int g(int); void f(void) { int g(); g(); }` |
| `err_typecheck_call_too_few_args_one` | E | `too few arguments to function call, single argument 'a' was not specified` |  | `void f(); void f(int a) { } void g(void) { f(); }` |
| `err_typecheck_call_too_many_args` | E | `too many arguments to function call, expected 1, have 2` |  | `f1(1, 2 << 40);` |
| `err_typecheck_call_too_many_args_one` | E | `too many arguments to function call, expected single argument 'a', have 2 arguments` |  | `void f(int a) { } void g(void) { f(); f(1, 2); }` |
| `err_typecheck_choose_expr_requires_constant` | E | `'__builtin_choose_expr' requires a constant expression` |  | `const int cx = 3; __builtin_choose_expr(cx, 1, 2);` |
| `err_typecheck_cond_expect_scalar` | E | `used type 'int[n]' where arithmetic or pointer type is required` |  | `(int[n])p;` |
| `err_typecheck_decl_incomplete_type` | E | `variable has incomplete type 'struct Q'` |  | `if (i) struct Q { int a; } x; struct Q y;` |
| `err_typecheck_field_variable_size` | E | `fields must have a constant size: 'variable length array in structure' extension will never be supported` |  | `struct Q { int a[i]; };` |
| `err_typecheck_illegal_increment_decrement` | E | `cannot increment value of type 'int[n]'` |  | `v++;` |
| `err_typecheck_incomplete_tag` | E | `incomplete definition of type 'struct S'` |  | `void f(struct S *a) { a->x; }` |
| `err_typecheck_indirection_requires_pointer` | E | `indirection requires pointer operand ('int' invalid)` |  | `* i = (1 = 2);` |
| `err_typecheck_invalid_lvalue_addrof` | E | `cannot take the address of an rvalue of type 'int'` |  | `&fs().a;` |
| `err_typecheck_invalid_operands` | E | `invalid operands to binary expression ('char[1]' and 'int')` |  | `void f(void) { if (1) { void g(void) { 1 = 2; } void h(void) { 3 = 4; } int k; int z = "" * 1;` |
| `err_typecheck_member_reference_struct_union` | E | `member reference base type 'int' is not a structure or union` |  | `void f(void) { g().a; }` |
| `err_typecheck_sclass_func` | E | `illegal storage class on function` |  | `auto int g(void);` |
| `err_typecheck_subscript_value` | E | `subscripted value is not an array, pointer, or vector` |  | `for (i[1]; i[1]; i[1]) i[1]; i = (1 = 2);` |
| `err_typename_invalid_storageclass` | E | `type name does not allow storage class to be specified` |  | `struct Q { extern int a; };` |
| `err_typename_requires_specqual` | E | `type name requires a specifier or qualifier` |  | `struct S { int a; x; i = 1 = 2;` |
| `err_undeclared_var_use` | E | `use of undeclared identifier 'nope'` |  | `switch (i) { case nope: ; }` |
| `err_unexpected_semi` | E | `unexpected ';' before ')'` |  | `for (;;;) { } i = (1 = 2);` |
| `err_unexpected_typedef` | E | `unexpected type name 'T': expected expression` |  | `typedef int T; void f(void) { int x = T; }` |
| `err_unexpected_typedef_ident` | E | `unexpected type name 'T': expected identifier` |  | `typedef int T; int f(a, T) int a; { return 1; }` |
| `err_unknown_typename` | E | `unknown type name 'a'` |  | `void f(a` |
| `err_unspecified_size_with_static` | E | `'static' may not be used without an array size` |  | `void f(int a[static]) { }` |
| `err_unspecified_vla_size_with_static` | E | `'static' may not be used with an unspecified variable length array size` |  | `void f(int a[static *]) { }` |
| `err_use_with_wrong_tag` | E | `use of 'S' with tag type that does not match previous declaration` |  | `union S x;` |
| `err_variable_object_no_init` | E | `variable-sized object may not be initialized` |  | `int x[n] = { 1 };` |
| `err_vm_func_decl` | E | `function declaration cannot have variably modified type` |  | `int (*g(void))[n];` |
| `err_void_only_param` | E | `'void' must be the first and only parameter if specified` |  | `void f(void, int a) { }` |
| `ext_implicit_function_decl_c99` | D | `call to undeclared function 'undefd'; ISO C99 and later do not support implicit function declarations` | `-Wimplicit-function-declaration` | `if (undefd(1)) { }` |
| `ext_implicit_lib_function_decl_c99` | D | `call to undeclared library function 'printf' with type 'int (const char *, ...)'; ISO C99 and later do not support implicit function declarations` | `-Wimplicit-function-declaration` | `void f(void) { printf("x"); }` |
| `ext_missing_type_specifier` | D | `type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int` | `-Wimplicit-int` | `f(void) { return 1; }` |
| `ext_param_not_declared` | D | `parameter 'b' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int` | `-Wimplicit-int` | `f(a, b) { return a; }` |
| `warn_atomic_member_access` | D | `accessing a member of an atomic structure or union is undefined behavior` | `-Watomic-access` | `_Atomic struct S x; x.a;` |
| `warn_builtin_unknown` | D | `use of unknown builtin '__builtin_nope'` | `-Wimplicit-function-declaration` | `void f(void) { __builtin_nope(1); }` |
| (the lexer) | P | `'$' in identifier` | `-Wdollar-in-identifier-extension` | `$x; i = (1 = 2);` |
| (the lexer) | W | `multi-character character constant` | `-Wmultichar` | `i = 'abc';` |
| (the lexer) | X | `missing terminating ' character` | `-Winvalid-pp-token` | `'a; i = (1 = 2);` |
| (the lexer) | X | `missing terminating '"' character` | `-Winvalid-pp-token` | `void f(void) { "abc` |
| `err_excess_initializers` | X | `excess elements in struct initializer` | `-Wexcess-initializers` | `struct S x = { 1, 2, 3 };` |
| `err_func_returning_qualified_void` | X | `function cannot return qualified void type 'const void'` | `-Wqualified-void-return-type` | `const void f(void) { return; }` |
| `ext_alignof_expr` | X | `'_Alignof' applied to an expression is a GNU extension` | `-Wgnu-alignof-expression` | `_Alignof(v);` |
| `ext_array_init_copy` | P | `initialization of an array of type 'int[2]' from a compound literal of type 'int[2]' is a GNU extension` | `-Wgnu-compound-literal-initializer` | `int x[2] = (int[2]){ 1, 2 };` |
| `ext_auto_type` | P | `'__auto_type' is a GNU extension` | `-Wgnu-auto-type` | `__auto_type x = 1;` |
| `ext_c_empty_initializer` | P | `use of an empty initializer is a C23 extension` | `-Wc23-extensions` | `int x = { };` |
| `ext_c_static_assert_no_message` | X | `'_Static_assert' with no message is a C23 extension` | `-Wc23-extensions` | `_Static_assert(1); i = (1 = 2);` |
| `ext_empty_struct_union` | P | `empty struct is a GNU extension` | `-Wgnu-empty-struct` | `struct { ; } x; i = 1 = 2;` |
| `ext_expr_not_ice` | P | `expression is not an integer constant expression; folding it to a constant is a GNU extension` | `-Wgnu-folding-constant` | `switch (i) { case ci: ; }` |
| `ext_extra_semi` | P | `extra ';' inside a struct` | `-Wextra-semi` | `struct { ; } x; i = 1 = 2;` |
| `ext_flexible_array_init` | P | `flexible array initialization is a GNU extension` | `-Wgnu-flexible-array-initializer` | `static struct { int a; int b[]; } x = { 1, { 2 } };` |
| `ext_forward_ref_enum` | P | `ISO C forbids forward references to 'enum' types` | `-Wpedantic` | `enum Nope x;` |
| `ext_gnu_conditional_expr` | P | `use of GNU ?: conditional expression extension, omitting middle operand` | `-Wgnu-conditional-omitted-operand` | `i ?: j;` |
| `ext_gnu_statement_expr` | P | `use of GNU statement expression extension` | `-Wgnu-statement-expression` | `int *f(void) { int x; return ({ &x; }); }` |
| `ext_gnu_void_ptr` | P | `arithmetic on pointers to void is a GNU extension` | `-Wgnu-pointer-arith` | `L: ; static int y = &&L - &&L;` |
| `ext_initializer_string_for_char_array_too_long` | X | `initializer-string for char array is too long` | `-Wexcess-initializers` | `char x[2] = "abc";` |
| `ext_no_declarators` | X | `declaration does not declare anything` | `-Wmissing-declarations` | `for (int; ; ) { }` |
| `ext_noreturn_main` | X | `'main' is not allowed to be declared _Noreturn` | `-Wmain` | `_Noreturn int main(void) { for (;;) ; }` |
| `ext_parameter_name_omitted_c23` | X | `omitting the parameter name in a function definition is a C23 extension` | `-Wc23-extensions` | `void f(int) { }` |
| `ext_predef_outside_function` | W | `predefined identifier is only valid inside function` | `-Wpredefined-identifier-outside-function` | `const char *q = __func__;` |
| `ext_typecheck_cast_nonscalar` | P | `C99 forbids casting nonscalar type 'struct S' to the same type` | `-Wpedantic` | `(struct S)s;` |
| `ext_typecheck_comparison_of_distinct_pointers` | X | `comparison of distinct pointer types ('int *' and 'char *')` | `-Wcompare-distinct-pointer-types` | `k = p == cp;` |
| `ext_typecheck_comparison_of_pointer_integer` | X | `comparison between pointer and integer ('int (*)(void)' and 'int')` | `-Wpointer-integer-compare` | `f0 == 1;` |
| `ext_typecheck_convert_incompatible_pointer_sign` | X | `returning 'unsigned int *' from a function with result type 'int *' converts between pointers to integer types with different sign` | `-Wpointer-sign` | `int * f(void) { return (unsigned *)p; }` |
| `ext_typecheck_convert_pointer_void_func` | P | `returning 'int (void)' from a function with result type 'void *' converts between void pointer and function pointer` | `-Wpedantic` | `void * f(void) { return f0; }` |
| `ext_typecheck_indirection_through_void_pointer` | X | `ISO C does not allow indirection on operand of type 'void *'` | `-Wvoid-ptr-dereference` | `if (*vp) { }` |
| `ext_typecheck_ordered_comparison_of_pointer_and_zero` | P | `ordered comparison between pointer and zero ('int *' and 'int') is an extension` | `-Wpedantic` | `k = p < 0;` |
| `ext_typecheck_zero_array_size` | P | `zero size arrays are an extension` | `-Wzero-length-array` | `int x[0];` |
| `ext_typedef_without_a_name` | X | `typedef requires a name` | `-Wmissing-declarations` | `typedef; i = (1 = 2);` |
| `ext_variadic_main` | X | `'main' is not allowed to be declared variadic` | `-Wmain` | `int main(int a, ...) { }` |
| `ext_vla_folded_to_constant` | X | `variable length array folded to constant array as an extension` | `-Wgnu-folding-constant` | `struct Q { int a[ci]; };` |
| `warn_addition_in_bitshift` | W | `operator '<<' has lower precedence than '+'; '+' will be evaluated first` | `-Wshift-op-parentheses` | `k = i << 1 + 1;` |
| `warn_array_index_exceeds_bounds` | W | `array index 5 is past the end of the array (that has type 'const char[2]')` | `-Warray-bounds` | `char c2 = __func__[5];` |
| `warn_array_index_precedes_bounds` | W | `array index -1 is before the beginning of the array` | `-Warray-bounds` | `i = arr[-1];` |
| `warn_attribute_on_function_definition` | W | `GCC does not allow 'noinline' attribute in this position on a function definition` | `-Wgcc-compat` | `int f(void) __attribute__((noinline)) { return 1; }` |
| `warn_attribute_precede_definition` | W | `attribute declaration must precede definition` | `-Wignored-attributes` | `int f(void) { return 1; } __attribute__((weak)) int f(void);` |
| `warn_decl_in_param_list` | W | `declaration of 'struct S' will not be visible outside of this function` | `-Wvisibility` | `void f(struct S { int x; } *a) { struct S b; }` |
| `warn_impcast_bitfield_precision_constant` | W | `implicit truncation from 'int' to bit-field changes value from 9 to 1` | `-Wbitfield-constant-conversion` | `bf.m = 9;` |
| `warn_impcast_different_enum_types` | W | `implicit conversion from enumeration type 'enum F2' to different enumeration type 'enum E'` | `-Wenum-conversion` | `enum E f(void) { return (enum F2 { ZZ })ZZ; }` |
| `warn_impcast_integer_precision_constant` | W | `implicit conversion from 'double' to '_Bool' changes value from 0.5 to true` | `-Wconstant-conversion`, `-Wimplicit-const-int-float-conversion`, `-Wliteral-conversion` | `if (0.5) { }` |
| `warn_impcast_literal_float_to_integer_out_of_range` | W | `implicit conversion of out of range value from 'double' to 'unsigned int' is undefined` | `-Wliteral-conversion` | `unsigned f(void) { return -1.0; }` |
| `warn_impcast_pointer_to_bool` | W | `address of array 'arr' will always evaluate to 'true'` | `-Wpointer-bool-conversion` | `if (arr) { }` |
| `warn_implicit_decl_requires_sysheader` | W | `declaration of built-in function 'fopen' requires inclusion of the header <stdio.h>` | `-Wbuiltin-requires-header` | `void f(void) { fopen("a", "b"); }` |
| `warn_int_to_pointer_cast` | W | `cast to 'int *' from smaller integer type 'int'` | `-Wint-to-pointer-cast` | `p = (int *)i;` |
| `warn_integer_constant_overflow` | W | `overflow in expression; result is -2147483648 with type 'int'` | `-Winteger-overflow` | `switch (i) { case 2147483647 + 1: ; }` |
| `warn_left_shift_always` | W | `converting the result of '<<' to a boolean always evaluates to true` | `-Wtautological-constant-compare` | `(void)__builtin_types_compatible_p(int[1 << 33 ? 2 : 3], int);` |
| `warn_logical_instead_of_bitwise` | W | `use of logical '&&' with constant operand` | `-Wconstant-logical-operand` | `if (i && 5) { }` |
| `warn_logical_not_on_lhs_of_check` | W | `logical not is only applied to the left hand side of this comparison` | `-Wlogical-not-parentheses` | `if (!i == j) { }` |
| `warn_main_one_arg` | W | `only one parameter on 'main' declaration` | `-Wmain` | `int main(int a) { }` |
| `warn_main_redefined` | W | `variable named 'main' with external linkage has undefined behavior` | `-Wmain` | `int main;` |
| `warn_non_prototype_changes_behavior` | W | `a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration` | `-Wdeprecated-non-prototype` | `f1(1); f2(2); void g(void) { 1 = 2; }` |
| `warn_not_compound_assign` | W | `use of unary operator that may be intended as compound assignment (-=)` |  | `i =- 1;` |
| `warn_null_pointer_compare` | W | `comparison of address of 'i' not equal to a null pointer is always true` | `-Wtautological-pointer-compare` | `static int y = &i != 0;` |
| `warn_pointer_to_int_cast` | W | `cast to smaller integer type 'int' from 'int *'` | `-Wpointer-to-int-cast` | `switch (i) { case (int)&i: ; }` |
| `warn_precedence_bitwise_rel` | W | `& has lower precedence than ==; == will be evaluated first` | `-Wparentheses` | `if (i & 1 == 0) { }` |
| `warn_redecl_library_builtin` | W | `incompatible redeclaration of library function 'printf'` | `-Wincompatible-library-redeclaration` | `void f(void) { int printf(int); }` |
| `warn_remainder_division_by_zero` | W | `division by zero is undefined` | `-Wdivision-by-zero` | `static double x = 1 / 0;` |
| `warn_shift_gt_typewidth` | W | `shift count >= width of type` | `-Wshift-count-overflow` | `const int cx = 3; int y = 1 << (cx * 20);` |
| `warn_shift_lhs_negative` | W | `shifting a negative signed value is undefined` | `-Wshift-negative-value` | `i = -1 << 1;` |
| `warn_shift_negative` | W | `shift count is negative` | `-Wshift-count-negative` | `i = i << -1;` |
| `warn_shift_result_gt_typewidth` | W | `signed shift result (0x180000000) requires 34 bits to represent, but 'int' only has 32 bits` | `-Wshift-overflow` | `i = 3 << 31;` |
| `warn_side_effects_unevaluated_context` | W | `expression with side effects has no effect in an unevaluated context` | `-Wunevaluated-expression` | `sizeof v[n++];` |
| `warn_standalone_specifier` | W | `'const' ignored on this declaration` | `-Wmissing-declarations` | `struct Q { int a; } const;` |
| `warn_static_main` | W | `'main' should not be declared static` | `-Wmain` | `static int main(void) { }` |
| `warn_strict_prototypes` | P | `a function declaration without a prototype is deprecated in all versions of C` | `-Wstrict-prototypes` | `f0(); void g(void) { 1 = 2; }` |
| `warn_strict_uses_without_prototype` | W | `passing arguments to 'g' without a prototype is deprecated in all versions of C and is not supported in C23` | `-Wdeprecated-non-prototype` | `void f(void) { int g(); g(1); } int g(int a, int b) { return a; }` |
| `warn_string_plus_char` | W | `adding 'char' to a string pointer does not append to the string` | `-Wstring-plus-char` | `cp = cp + 'a';` |
| `warn_string_plus_int` | W | `adding 'int' to a string does not append to the string` | `-Wstring-plus-int` | `static char *y = "abc" + 1;` |
| `warn_tentative_incomplete_array` | W | `tentative array definition assumed to have one element` |  | `static int x[]; void f(void) { x[0] = 1; }` |
| `warn_type_attribute_wrong_type` | W | `'noreturn' only applies to function types; type here is 'int'` | `-Wignored-attributes` | `int x __attribute__((noreturn));` |
| `warn_unused_comma_left_operand` | W | `left operand of comma operator has no effect` | `-Wunused-value` | `switch (i) { case (1, 2): ; }` |
| `warn_xor_used_as_pow_base` | W | `result of '10 ^ 3' is 9; did you mean '1e3'?` | `-Wxor-used-as-pow` | `k = 10 ^ 3;` |
| `warn_xor_used_as_pow_base_extra` | W | `result of '2 ^ 8' is 10; did you mean '1 << 8' (256)?` | `-Wxor-used-as-pow` | `k = 2 ^ 8;` |
| `note_array_declared_here` | N | `array 'arr' declared here` |  | `const int cx = 5; i = arr[cx];` |
| `note_conflicting_prototype` | N | `conflicting prototype is here` |  | `f1(1); f2(2); void g(void) { 1 = 2; }` |
| `note_constexpr_var_init_non_constant` | N | `initializer of 'cx' is not a constant expression` |  | `const int cx = i; _Static_assert(cx == 3, "");` |
| `note_equivalent_internal_linkage_decl` | N | `declared here` |  | `void f(int n, int a[n]) { sizeof a; a++; }` |
| `note_expr_divide_by_zero` | N | `division by zero` |  | `switch (i) { case 1 / 0: ; }` |
| `note_expr_evaluates_to` | N | `expression evaluates to '8 == 19'` |  | `int f(a, b) int a; char *b; { _Static_assert(sizeof __PRETTY_FUNCTION__ == sizeof "int f(int, char *)", "")...` |
| `note_flexible_array_member` | N | `initialized flexible array member 'b' is here` |  | `struct { int a; int b[]; } x = { 1, { 2 } };` |
| `note_forward_declaration` | N | `forward declaration of 'struct Q'` |  | `if (i) struct Q { int a; } x; struct Q y;` |
| `note_function_warning_silence` | N | `prefix with the address-of operator to silence this warning` |  | `if (f0) { }` |
| `note_logical_instead_of_bitwise_change_operator` | N | `use '&' for a bitwise operation` |  | `if (i && 5) { }` |
| `note_logical_instead_of_bitwise_remove_constant` | N | `remove constant to silence this warning` |  | `if (i && 5) { }` |
| `note_logical_not_fix` | N | `add parentheses after the '!' to evaluate the comparison first` |  | `if (!i == j) { }` |
| `note_logical_not_silence_with_parens` | N | `add parentheses around left hand side expression to silence this warning` |  | `if (!i == j) { }` |
| `note_main_remove_noreturn` | N | `remove '_Noreturn'` |  | `_Noreturn int main(void) { for (;;) ; }` |
| `note_matching` | N | `to match this '('` |  | `int x(, y = 1; i = 2 = 3;` |
| `note_precedence_bitwise_first` | N | `place parentheses around the & expression to evaluate it first` |  | `if (i & 1 == 0) { }` |
| `note_precedence_silence` | N | `place parentheses around the '==' expression to silence this warning` |  | `if (i & 1 == 0) { }` |
| `note_previous_builtin_declaration` | N | `'printf' is a builtin with type 'int (const char *, ...)'` |  | `void f(void) { int printf(int); }` |
| `note_previous_decl` | N | `'g' declared here` |  | `int g(int); void f(void) { int g(); g(); }` |
| `note_previous_declaration` | N | `previous declaration is here` |  | `void f(void) { extern int x; } float x;` |
| `note_previous_definition` | N | `previous definition is here` |  | `for (int x = 0, x = 1; ; ) { }` |
| `note_previous_implicit_declaration` | N | `previous implicit declaration is here` |  | `void f(void) { g(1); } int g(float a) { return 1; }` |
| `note_previous_use` | N | `previous use is here` |  | `union S x;` |
| `note_string_plus_scalar_silence` | N | `use array indexing to silence this warning` |  | `static char *y = "abc" + 1;` |
| `note_type_being_defined` | N | `definition of 'struct Q' is not complete until the closing '}'` |  | `struct Q { int a; struct Q b; };` |
| `note_typecheck_assign_const` | N | `variable 'a' declared const here` |  | `void f(int a[const]) { a++; }` |
| `note_xor_used_as_pow_silence` | N | `replace expression with '0x2 ^ 8' to silence this warning` |  | `k = 2 ^ 8;` |

## Appendix B: the rows

### B.1 Statements

#### `1-case`: `case` and `default`

| input | Clang 18 |
|---|---|
| `switch (i) { case 1: ; case 1: ; }` | `29 E duplicate case value '1'`<br>`19 N previous case defined here` |
| `switch (i) { case 1: ; case 2: ; case 1: ; case 1: ; }` | `39 E duplicate case value '1'`<br>`19 N previous case defined here`<br>`49 E duplicate case value '1'`<br>`39 N previous case defined here` |
| `switch (i) { case 1: ; case EB: ; }` | `29 E duplicate case value: '1' and 'EB' both equal '1'`<br>`19 N previous case defined here` |
| `switch (e) { case EA: ; case 0: ; }` | `30 E duplicate case value: 'EA' and '0' both equal '0'`<br>`19 N previous case defined here` |
| `switch (e) { case EA: ; case EA: ; }` | `30 E duplicate case value 'EA'`<br>`19 N previous case defined here` |
| `switch (i) { default: ; default: ; }` | `14 E multiple default labels in one switch`<br>`25 N previous case defined here` |
| `switch (i) { default: ; default: ; default: ; }` | `25 E multiple default labels in one switch`<br>`36 N previous case defined here`<br>`14 E multiple default labels in one switch`<br>`25 N previous case defined here` |
| `switch (i) { case 0x100000000: ; }` | `19 W overflow converting case value to switch condition type (4294967296 to 0) [-Wswitch]` |
| `switch (i) { case 0xffffffff: ; }` | — |
| `switch (i) { case -1: ; case 0xffffffff: ; }` | `30 E duplicate case value '-1'`<br>`19 N previous case defined here` |
| `switch (u) { case -1: ; }` | — |
| `switch (u) { case -1: ; case 0xffffffff: ; }` | `30 E duplicate case value '4294967295'`<br>`19 N previous case defined here` |
| `switch (c) { case 300: ; }` | `19 W overflow converting case value to switch condition type (300 to 44) [-Wswitch]` |
| `switch (c) { case 128: ; case 'a': ; case 97: ; }` | `19 W overflow converting case value to switch condition type (128 to -128) [-Wswitch]`<br>`43 E duplicate case value '97'`<br>`31 N previous case defined here` |
| `switch ((unsigned char)c) { case 256: ; case -1: ; }` | `46 W overflow converting case value to switch condition type (-1 to 255) [-Wswitch]`<br>`34 W overflow converting case value to switch condition type (256 to 0) [-Wswitch]` |
| `switch ((short)i) { case 70000: ; }` | `26 W overflow converting case value to switch condition type (70000 to 4464) [-Wswitch]` |
| `switch (l) { case 0x100000000: ; case 0xffffffffffffffff: ; }` | — |
| `switch (b) { case 2: ; }` | `1 W switch condition has boolean value [-Wswitch-bool]`<br>`19 W overflow converting case value to switch condition type (2 to 0) [-Wswitch]` |
| `switch (ps->a) { case 1: ; }` | — |
| `switch (i) { case j: ; }` | `19 E expression is not an integer constant expression` |
| `switch (i) { case ci: ; }` | `19 P expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]` |
| `switch (i) { case 1.0: ; }` | `19 E integer constant expression must have integer type, not 'double'` |
| `switch (i) { case (int)1.5: ; }` | — |
| `switch (i) { case "x": ; }` | `19 E integer constant expression must have integer type, not 'char[2]'` |
| `switch (i) { case s: ; }` | `19 E integer constant expression must have integer type, not 'struct S'` |
| `switch (i) { case p: ; }` | `19 E integer constant expression must have integer type, not 'int *'` |
| `switch (i) { case f0(): ; }` | `19 E expression is not an integer constant expression` |
| `switch (i) { case (1, 2): ; }` | `19 P expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`<br>`20 W left operand of comma operator has no effect [-Wunused-value]` |
| `switch (i) { case 1, 2: ; }` | `20 E expected ':' after 'case'`<br>`20 E expected expression` |
| `switch (i) { case 1 / 0: ; }` | `19 E expression is not an integer constant expression`<br>`21 N division by zero` |
| `switch (i) { case 2147483647 + 1: ; }` | `30 W overflow in expression; result is -2147483648 with type 'int' [-Winteger-overflow]` |
| `switch (i) { case 1 << 40: ; }` | — |
| `switch (i) { case (int)&i: ; }` | `19 W cast to smaller integer type 'int' from 'int *' [-Wpointer-to-int-cast]`<br>`19 E expression is not an integer constant expression` |
| `switch (i) { case nope: ; }` | `19 E use of undeclared identifier 'nope'` |
| `switch (i) { case sizeof(int): ; }` | — |
| `switch (i) { case (i, 1): ; }` | `20 E expression is not an integer constant expression`<br>`20 W left operand of comma operator has no effect [-Wunused-value]` |
| `switch (i) { case 0 && i: ; }` | `19 P expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]` |
| `switch (i) { case 0 && 1/0: ; }` | — |
| `switch (i) { case i = 1: ; }` | `19 E expression is not an integer constant expression` |
| `switch (d) { case 1: ; case 1: ; }` | `1 E statement requires expression of integer type ('double' invalid)` |
| `switch (i) { case 1 ... 3: ; }` | `21 P use of GNU case range extension [-Wgnu-case-range]` |
| `switch (i) { case 3 ... 1: ; }` | `21 P use of GNU case range extension [-Wgnu-case-range]`<br>`19 W empty case range specified` |
| `switch (i) { case 1 ... 3: ; case 2: ; }` | `21 P use of GNU case range extension [-Wgnu-case-range]`<br>`19 E duplicate case value '2'`<br>`35 N previous case defined here` |
| `switch (i) { case 1: ; case 0 ... 5: ; }` | `31 P use of GNU case range extension [-Wgnu-case-range]`<br>`29 E duplicate case value '1'`<br>`19 N previous case defined here` |
| `switch (i) { case -5 ... j: ; }` | `22 P use of GNU case range extension [-Wgnu-case-range]`<br>`26 E expression is not an integer constant expression` |
| `const int n = 3; switch (i) { case n: ; case 3: ; }` | `36 P expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`<br>`46 E duplicate case value: 'n' and '3' both equal '3'`<br>`36 N previous case defined here` |
| `switch (i) { case (_Bool)5: ; }` | — |
| `switch (1ll << 40) { case 1ll << 40: ; }` | — |
| `switch (i) { case 1u: ; case 2l: ; }` | — |
| `switch (i) { case 1.5: ; }` | `19 E integer constant expression must have integer type, not 'double'` |
| `switch (i) { case (char)200: ; }` | — |
| `switch (i) { case (void)0: ; }` | `19 E integer constant expression must have integer type, not 'void'` |
| `switch (i) { case (vp ? 1 : 2): ; }` | `20 E expression is not an integer constant expression` |
| `enum L { N = -1, P = 1 } x; switch (x) { case 5000000000: ; }` | `47 W overflow converting case value to switch condition type (5000000000 to 705032704) [-Wswitch]`<br>`47 W case value not in enumerated type 'enum L' [-Wswitch]`<br>`37 W enumeration values 'N' and 'P' not handled in switch [-Wswitch]` |

#### `1-cond`: conditions

| input | Clang 18 | tree |
|---|---|---|
| `if (s) ;` | `1 E statement requires expression of scalar type ('struct S' invalid)`<br>`8 W if statement has empty body [-Wempty-body]`<br>`8 N put the semicolon on a separate line to silence this warning` | `IfStmt {RecoveryExpr '_Bool' contains-errors {Ref 'struct S' lvalue Var 's' 'struct S'}, NullStmt}` |
| `if (s) { }` | `1 E statement requires expression of scalar type ('struct S' invalid)` | `IfStmt {RecoveryExpr '_Bool' contains-errors {Ref 'struct S' lvalue Var 's' 'struct S'}, CompoundStmt}` |
| `if (un) { }` | `1 E statement requires expression of scalar type ('union U' invalid)` | `IfStmt {RecoveryExpr '_Bool' contains-errors {Ref 'union U' lvalue Var 'un' 'union U'}, CompoundStmt}` |
| `if (fv()) { }` | `1 E statement requires expression of scalar type ('void' invalid)` | `IfStmt {RecoveryExpr '_Bool' contains-errors {CallExpr 'void' {Imp 'void (*)(void)' <FunctionToPointerDecay> {Ref 'void (void)' Function 'fv' 'void (void)'}}}, CompoundStmt}` |
| `while (s) { }` | `1 E statement requires expression of scalar type ('struct S' invalid)` | `WhileStmt {RecoveryExpr '_Bool' contains-errors {Ref 'struct S' lvalue Var 's' 'struct S'}, CompoundStmt}` |
| `do { } while (s);` | `1 E statement requires expression of scalar type ('struct S' invalid)` | `(empty)` |
| `for (; s; ) { }` | `1 E statement requires expression of scalar type ('struct S' invalid)` | `ForStmt {<<<NULL>>>, <<<NULL>>>, RecoveryExpr '_Bool' contains-errors {Ref 'struct S' lvalue Var 's' 'struct S'}, <<<NULL>>>, CompoundStmt}` |
| `for (; fv(); ) { }` | `1 E statement requires expression of scalar type ('void' invalid)` | `ForStmt {<<<NULL>>>, <<<NULL>>>, RecoveryExpr '_Bool' contains-errors {CallExpr 'void' {Imp 'void (*)(void)' <FunctionToPointerDecay> {Ref 'void (void)' Function 'fv' 'void (void)'}}}, <<<NULL>>>, CompoundStmt}` |
| `if (arr) { }` | `5 W address of array 'arr' will always evaluate to 'true' [-Wpointer-bool-conversion]` | `IfStmt {Imp 'int *' <ArrayToPointerDecay> {Ref 'int[3]' lvalue Var 'arr' 'int[3]'}, CompoundStmt}` |
| `if (f0) { }` | `5 W address of function 'f0' will always evaluate to 'true' [-Wpointer-bool-conversion]`<br>`5 N prefix with the address-of operator to silence this warning` | `IfStmt {Imp 'int (*)(void)' <FunctionToPointerDecay> {Ref 'int (void)' Function 'f0' 'int (void)'}, CompoundStmt}` |
| `if (&i) { }` | `6 W address of 'i' will always evaluate to 'true' [-Wpointer-bool-conversion]` | `IfStmt {UnaryOperator 'int *' prefix '&' cannot overflow {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt}` |
| `if (cd) { }` | — | `IfStmt {Imp '_Complex double' <LValueToRValue> {Ref '_Complex double' lvalue Var 'cd' '_Complex double'}, CompoundStmt}` |
| `if (p) { }` | — | `IfStmt {Imp 'int *' <LValueToRValue> {Ref 'int *' lvalue Var 'p' 'int *'}, CompoundStmt}` |
| `if (ai) { }` | — | `IfStmt {Imp 'int' <AtomicToNonAtomic> {Imp '_Atomic(int)' <LValueToRValue> {Ref '_Atomic(int)' lvalue Var 'ai' '_Atomic(int)'}}, CompoundStmt}` |
| `if (b) { }` | — | `IfStmt {Imp '_Bool' <LValueToRValue> {Ref '_Bool' lvalue Var 'b' '_Bool'}, CompoundStmt}` |
| `if (e) { }` | — | `IfStmt {Imp 'enum E' <LValueToRValue> {Ref 'enum E' lvalue Var 'e' 'enum E'}, CompoundStmt}` |
| `if (d) { }` | — | `IfStmt {Imp 'double' <LValueToRValue> {Ref 'double' lvalue Var 'd' 'double'}, CompoundStmt}` |
| `if (1.0) { }` | — | `IfStmt {FloatingLiteral 'double' 1.000000e+00, CompoundStmt}` |
| `if ("x") { }` | — | `IfStmt {Imp 'char *' <ArrayToPointerDecay> {StringLiteral 'char[2]' lvalue "x"}, CompoundStmt}` |
| `if (inc) { }` | `1 E statement requires expression of scalar type ('struct I' invalid)` | `IfStmt {RecoveryExpr '_Bool' contains-errors {Ref 'struct I' lvalue Var 'inc' 'struct I'}, CompoundStmt}` |
| `if ((void)0) { }` | `1 E statement requires expression of scalar type ('void' invalid)` | `IfStmt {RecoveryExpr '_Bool' contains-errors {CStyleCastExpr 'void' <ToVoid> {IntegerLiteral 'int' 0}}, CompoundStmt}` |
| `if (vp) { }` | — | `IfStmt {Imp 'void *' <LValueToRValue> {Ref 'void *' lvalue Var 'vp' 'void *'}, CompoundStmt}` |
| `if (fs()) { }` | `1 E statement requires expression of scalar type ('struct S' invalid)` | `IfStmt {RecoveryExpr '_Bool' contains-errors {CallExpr 'struct S' {Imp 'struct S (*)(void)' <FunctionToPointerDecay> {Ref 'struct S (void)' Function 'fs' 'struct S (void)'}}}, CompoundStmt}` |
| `while (arr) { }` | `8 W address of array 'arr' will always evaluate to 'true' [-Wpointer-bool-conversion]` | `WhileStmt {Imp 'int *' <ArrayToPointerDecay> {Ref 'int[3]' lvalue Var 'arr' 'int[3]'}, CompoundStmt}` |
| `while ("x") { }` | — | `WhileStmt {Imp 'char *' <ArrayToPointerDecay> {StringLiteral 'char[2]' lvalue "x"}, CompoundStmt}` |
| `if (0.5) { }` | `5 W implicit conversion from 'double' to '_Bool' changes value from 0.5 to true [-Wliteral-conversion]` | `IfStmt {FloatingLiteral 'double' 5.000000e-01, CompoundStmt}` |
| `while (f0) { }` | `8 W address of function 'f0' will always evaluate to 'true' [-Wpointer-bool-conversion]`<br>`8 N prefix with the address-of operator to silence this warning` | `WhileStmt {Imp 'int (*)(void)' <FunctionToPointerDecay> {Ref 'int (void)' Function 'f0' 'int (void)'}, CompoundStmt}` |
| `if (*vp) { }` | `5 X ISO C does not allow indirection on operand of type 'void *' [-Wvoid-ptr-dereference]`<br>`1 E statement requires expression of scalar type ('void' invalid)` | `IfStmt {RecoveryExpr '_Bool' contains-errors {UnaryOperator 'void' prefix '*' cannot overflow {Imp 'void *' <LValueToRValue> {Ref 'void *' lvalue Var 'vp' 'void *'}}}, CompoundStmt}` |
| `if (nope) { }` | `5 E use of undeclared identifier 'nope'` | `IfStmt {RecoveryExpr '<dependent type>' contains-errors lvalue, CompoundStmt}` |
| `if (undefd(1)) { }` | `5 D call to undeclared function 'undefd'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` | `IfStmt {CallExpr 'int' {Imp 'int (*)()' <FunctionToPointerDecay> {Ref 'int ()' Function 'undefd' 'int ()'}, IntegerLiteral 'int' 1}, CompoundStmt}` |
| `if ('a') { }` | — | `IfStmt {CharacterLiteral 'int' 97, CompoundStmt}` |
| `if (!arr) { }` | `6 W address of array 'arr' will always evaluate to 'true' [-Wpointer-bool-conversion]` | `IfStmt {UnaryOperator 'int' prefix '!' cannot overflow {Imp 'int *' <ArrayToPointerDecay> {Ref 'int[3]' lvalue Var 'arr' 'int[3]'}}, CompoundStmt}` |
| `if (p == 0) { }` | — | `IfStmt {BinaryOperator 'int' '==' {Imp 'int *' <LValueToRValue> {Ref 'int *' lvalue Var 'p' 'int *'}, Imp 'int *' <NullToPointer> {IntegerLiteral 'int' 0}}, CompoundStmt}` |

#### `1-decl-as-body`: a declaration as a body

| input | Clang 18 | tree |
|---|---|---|
| `if (i) int x;` | — | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int'}}` |
| `if (i) int x; else j = 1;` | — | `IfStmt has_else {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int'}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'j' 'int', IntegerLiteral 'int' 1}}` |
| `if (i) ; else int x;` | — | `IfStmt has_else {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, NullStmt, DeclStmt {VarDecl x 'int'}}` |
| `while (i) int x;` | — | `WhileStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int'}}` |
| `do int x; while (i);` | — | `DoStmt {DeclStmt {VarDecl x 'int'}, Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}` |
| `for (;;) int x;` | — | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, DeclStmt {VarDecl x 'int'}}` |
| `for (;;) typedef int T;` | — | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, DeclStmt {TypedefDecl T 'int' {BuiltinType 'int'}}}` |
| `switch (i) int x;` | — | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int'}}` |
| `if (i) int x = 1 = 2;` | `18 E expression is not assignable` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int' cinit {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}}` |
| `if (i) struct Q { int a; } x; struct Q y;` | `40 E variable has incomplete type 'struct Q'`<br>`38 N forward declaration of 'struct Q'` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {RecordDecl struct Q definition {FieldDecl a 'int'}, VarDecl x 'struct Q'}}; DeclStmt {RecordDecl struct Q, VarDecl invalid y 'struct Q'}` |
| `if (i) _Static_assert(0, "a");` | `23 E static assertion failed: a` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {StaticAssertDecl {Imp '_Bool' <IntegralToBoolean> {IntegerLiteral 'int' 0}, StringLiteral 'NULL TYPE' lvalue "a"}}}` |
| `if (i) extern int x;` | — | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int' extern}}` |
| `if (i) int x; x = 1;` | `15 E use of undeclared identifier 'x'` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int'}}` |
| `if (i) int x[j];` | — | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int[j]'}}` |
| `if (i) int g(void) { }` | `20 E function definition is not allowed here` | `(empty)` |
| `if (i) __extension__ int x;` | `22 E expected expression` | `(empty)` |
| `if (i) typedef int T; T y;` | `23 E use of undeclared identifier 'T'` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {TypedefDecl T 'int' {BuiltinType 'int'}}}` |
| `if (i) __attribute__((unused)) int x;` | — | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int' {UnusedAttr unused}}}` |
| `if (i) L: int x;` | `11 X label followed by a declaration is a C23 extension [-Wc23-extensions]` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, LabelStmt 'L' {DeclStmt {VarDecl x 'int'}}}` |

#### `1-for`: `for`

| input | Clang 18 |
|---|---|
| `for (int x = 0; x < 3; x++) ;` | — |
| `for (int x = 0; x < 3; x++) { int x = 1; }` | — |
| `for (int x = 0; ; ) { } x = 1;` | `25 E use of undeclared identifier 'x'` |
| `int x; for (int x = 0; ; ) { }` | — |
| `for (int x = 0, y = 1; ; ) { }` | — |
| `for (int x = 0, x = 1; ; ) { }` | `17 E redefinition of 'x'`<br>`10 N previous definition is here` |
| `for (auto int x = 0; ; ) { }` | — |
| `for (register int x = 0; ; ) { }` | — |
| `for (static int x = 0; ; ) { }` | `17 E declaration of non-local variable in 'for' loop` |
| `for (extern int x; ; ) { }` | `17 E declaration of non-local variable in 'for' loop` |
| `for (typedef int T; ; ) { }` | `18 E non-variable declaration in 'for' loop` |
| `for (_Thread_local static int x; ; ) { }` | `31 E declaration of non-local variable in 'for' loop` |
| `for (int g(void); ; ) { }` | `10 E non-variable declaration in 'for' loop` |
| `for (int x, g(void); ; ) { }` | — |
| `for (struct Q { int a; } q; ; ) { }` | — |
| `for (struct Q { int a; }; ; ) { }` | `13 E non-variable declaration in 'for' loop` |
| `for (struct Q; ; ) { }` | `13 E non-variable declaration in 'for' loop` |
| `for (enum { X1 } x = X1; ; ) { }` | — |
| `for (enum { X1 }; ; ) { }` | `6 E non-variable declaration in 'for' loop` |
| `for (int; ; ) { }` | `6 X declaration does not declare anything [-Wmissing-declarations]` |
| `for (_Static_assert(1, ""); ; ) { }` | `6 E expected identifier or '('`<br>`31 E expected ';' in 'for' statement specifier` |
| `for (int x[i]; ; ) { }` | — |
| `for (__extension__ int x = 0; ; ) { }` | `20 E expected expression` |
| `for (__attribute__((unused)) int x = 0; ; ) { }` | — |
| `for (extern int x, y; ; ) { }` | `17 E declaration of non-local variable in 'for' loop`<br>`20 E declaration of non-local variable in 'for' loop` |
| `for (static int x, y = 1; ; ) { }` | `17 E declaration of non-local variable in 'for' loop`<br>`20 E declaration of non-local variable in 'for' loop` |
| `for (nope x; ; ) { }` | `6 E use of undeclared identifier 'nope'` |
| `typedef int T; for (T x = 0; ; ) { }` | — |
| `typedef int T; for (T = 0; ; ) { }` | `23 E expected identifier or '('`<br>`30 E expected ';' in 'for' statement specifier` |
| `for (x; ; ) { }` | `6 E use of undeclared identifier 'x'` |
| `for (i = 0, j = 0; i < 3; i++, j++) { }` | — |
| `for (;;) ;` | — |
| `for (int x = 0; int y = x; ) { }` | `17 E expected expression` |
| `for (int x = nope; ; x++) x++;` | `14 E use of undeclared identifier 'nope'` |
| `for (int x = 0; ; ) for (int x = 1; ; ) ;` | — |
| `for (s; ; ) { }` | `6 W expression result unused [-Wunused-value]` |
| `for (; ; s) { }` | `10 W expression result unused [-Wunused-value]` |
| `for (fv(); ; fv()) { }` | — |
| `for (int x = 0; x; ) { extern int x; }` | — |
| `for (_Noreturn int x; ; ) { }` | `6 E '_Noreturn' can only appear on functions` |
| `for (inline int x; ; ) { }` | `6 E 'inline' can only appear on functions` |
| `for (int x : arr) { }` | `12 E expected ';' in 'for' statement specifier`<br>`12 E expected expression` |
| `for (int f0 = 1; ; ) { f0++; }` | — |
| `for (int x = 0; ; ) int y;` | — |

#### `1-labels`: labels and `goto`

| input | Clang 18 |
|---|---|
| `L: ;` | — |
| `L: i = 1; goto L;` | — |
| `L: ; L: ;` | `6 E redefinition of label 'L'`<br>`1 N previous definition is here` |
| `L: ; L: ; L: ; goto L;` | `6 E redefinition of label 'L'`<br>`1 N previous definition is here`<br>`11 E redefinition of label 'L'`<br>`1 N previous definition is here` |
| `goto L;` | `6 E use of undeclared label 'L'` |
| `goto L; goto L;` | `6 E use of undeclared label 'L'` |
| `goto L; goto M;` | `6 E use of undeclared label 'L'`<br>`14 E use of undeclared label 'M'` |
| `goto L; { L: ; }` | — |
| `{ L: ; } { L: ; }` | `12 E redefinition of label 'L'`<br>`3 N previous definition is here` |
| `L: }` | `4 X label at end of compound statement is a C23 extension [-Wc23-extensions]`<br>`end:1 E extraneous closing brace ('}')` |
| `{ L: }` | `6 X label at end of compound statement is a C23 extension [-Wc23-extensions]` |
| `L: M: }` | `7 X label at end of compound statement is a C23 extension [-Wc23-extensions]`<br>`end:1 E extraneous closing brace ('}')` |
| `L: int x;` | `4 X label followed by a declaration is a C23 extension [-Wc23-extensions]` |
| `L: int x = 1; x++;` | `4 X label followed by a declaration is a C23 extension [-Wc23-extensions]` |
| `L: typedef int T;` | `4 X label followed by a declaration is a C23 extension [-Wc23-extensions]` |
| `L: struct S t;` | `4 X label followed by a declaration is a C23 extension [-Wc23-extensions]` |
| `L: _Static_assert(1, "");` | `4 X label followed by a declaration is a C23 extension [-Wc23-extensions]` |
| `L: extern int x;` | `4 X label followed by a declaration is a C23 extension [-Wc23-extensions]` |
| `{ L: int x; }` | `6 X label followed by a declaration is a C23 extension [-Wc23-extensions]` |
| `switch (i) { case 1: int x; }` | `22 X label followed by a declaration is a C23 extension [-Wc23-extensions]` |
| `switch (i) { default: int x; }` | `23 X label followed by a declaration is a C23 extension [-Wc23-extensions]` |
| `switch (i) { case 1: }` | `22 X label at end of compound statement is a C23 extension [-Wc23-extensions]` |
| `switch (i) { default: }` | `23 X label at end of compound statement is a C23 extension [-Wc23-extensions]` |
| `switch (i) { case 1: case 2: }` | `30 X label at end of compound statement is a C23 extension [-Wc23-extensions]` |
| `switch (i) { case 1: default: }` | `31 X label at end of compound statement is a C23 extension [-Wc23-extensions]` |
| `switch (i) { case 1: L: }` | `25 X label at end of compound statement is a C23 extension [-Wc23-extensions]` |
| `L: case 1: ;` | `4 E 'case' statement not in switch statement` |
| `if (i) L: int x;` | `11 X label followed by a declaration is a C23 extension [-Wc23-extensions]` |
| `while (i) L: ;` | — |
| `goto 1;` | `6 E expected identifier`<br>`6 W expression result unused [-Wunused-value]` |
| `goto;` | `5 E expected identifier` |
| `goto *p;` | `6 P use of GNU indirect-goto extension [-Wgnu-label-as-value]`<br>`1 E indirect goto in function with no address-of-label expressions` |
| `goto *vp;` | `6 P use of GNU indirect-goto extension [-Wgnu-label-as-value]`<br>`1 E indirect goto in function with no address-of-label expressions` |
| `goto L` | `7 E expected ';' after goto statement`<br>`6 E use of undeclared label 'L'` |
| `goto L M;` | `7 E expected ';' after goto statement`<br>`6 E use of undeclared label 'L'` |
| `int L; L: L = 1; goto L;` | — |
| `typedef int T; T: ; goto T;` | — |
| `i: i = 1; goto i;` | — |
| `L: __attribute__((unused)) ;` | — |
| `L: __attribute__((unused)) int x;` | `28 X label followed by a declaration is a C23 extension [-Wc23-extensions]` |
| `L: __attribute__((unused)) i = 1;` | — |
| `__label__ L; L: ;` | — |
| `L:: ;` | `2 E expected ';' after expression`<br>`1 E use of undeclared identifier 'L'`<br>`2 E expected expression` |
| `L: ; goto l;` | `11 E use of undeclared label 'l'` |
| `L: else ;` | `4 E expected expression` |
| `Lonely: ; goto Lonley;` | `16 E use of undeclared label 'Lonley'` |
| `case 1: }` | `1 E 'case' statement not in switch statement`<br>`9 E expected statement`<br>`end:1 E extraneous closing brace ('}')` |
| `int g(void); L: g(); int g(void);` | — |
| `goto L; int x; L: ;` | — |

#### `1-nested-switch`: nesting

| input | Clang 18 | tree |
|---|---|---|
| `switch (i) { case 1: { int x = 1; case 2: x++; } }` | — | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, CompoundStmt {DeclStmt {VarDecl used x 'int' cinit {IntegerLiteral 'int' 1}}, CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 2}, UnaryOperator 'int' postfix '++' {Ref 'int' lvalue Var 'x' 'int'}}}}}}` |
| `switch (i) { int x = 1; case 1: x++; }` | — | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {DeclStmt {VarDecl used x 'int' cinit {IntegerLiteral 'int' 1}}, CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, UnaryOperator 'int' postfix '++' {Ref 'int' lvalue Var 'x' 'int'}}}}` |
| `switch (i) { case 1: for (;;) { case 2: continue; } default: break; }` | — | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt {CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 2}, ContinueStmt}}}}, DefaultStmt {BreakStmt}}}` |
| `switch (i) switch (j) { case 1: ; }` | — | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'j' 'int'}, CompoundStmt {CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, NullStmt}}}}` |
| `switch (i) { case 1: switch (i) { case 1: ; case 1: ; } }` | `50 E duplicate case value '1'`<br>`40 N previous case defined here` | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, NullStmt}}}` |
| `switch (i) { case 1: int x; int y; }` | `22 X label followed by a declaration is a C23 extension [-Wc23-extensions]` | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, DeclStmt {VarDecl x 'int'}}, DeclStmt {VarDecl y 'int'}}}` |
| `switch (i) { case 1: ; int x; case 2: x = 1; }` | — | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, NullStmt}, DeclStmt {VarDecl used x 'int'}, CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 2}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'x' 'int', IntegerLiteral 'int' 1}}}}` |
| `while (1) { L: break; }` | — | `WhileStmt {IntegerLiteral 'int' 1, CompoundStmt {LabelStmt 'L' {BreakStmt}}}` |
| `do { continue; } while (0);` | — | `DoStmt {CompoundStmt {ContinueStmt}, IntegerLiteral 'int' 0}` |
| `{ { { } } }` | — | `CompoundStmt {CompoundStmt {CompoundStmt}}` |
| `{ int x; } { int x; }` | — | `CompoundStmt {DeclStmt {VarDecl x 'int'}}; CompoundStmt {DeclStmt {VarDecl x 'int'}}` |
| `int x; { int x; { int x; } }` | — | `DeclStmt {VarDecl x 'int'}; CompoundStmt {DeclStmt {VarDecl x 'int'}, CompoundStmt {DeclStmt {VarDecl x 'int'}}}` |
| `{ int x; } x = 1;` | `12 E use of undeclared identifier 'x'` | `CompoundStmt {DeclStmt {VarDecl x 'int'}}` |
| `i = 1; int x; x = 1; int y = x;` | — | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}; DeclStmt {VarDecl used x 'int'}; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'x' 'int', IntegerLiteral 'int' 1}; DeclStmt {VarDecl y 'int' cinit {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'x' 'int'}}}` |
| `if (i) int x;` | — | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int'}}` |
| `while (i) int x;` | — | `WhileStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int'}}` |
| `if (i) int x; else j = 1;` | — | `IfStmt has_else {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int'}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'j' 'int', IntegerLiteral 'int' 1}}` |
| `if (i) { int x; } x = 1;` | `19 E use of undeclared identifier 'x'` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {DeclStmt {VarDecl x 'int'}}}` |
| `do int x; while (i);` | — | `DoStmt {DeclStmt {VarDecl x 'int'}, Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}` |
| `for (;;) typedef int T;` | — | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, DeclStmt {TypedefDecl T 'int' {BuiltinType 'int'}}}` |
| `if (i) struct Q { int a; } x; struct Q y;` | `40 E variable has incomplete type 'struct Q'`<br>`38 N forward declaration of 'struct Q'` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {RecordDecl struct Q definition {FieldDecl a 'int'}, VarDecl x 'struct Q'}}; DeclStmt {RecordDecl struct Q, VarDecl invalid y 'struct Q'}` |
| `if (i) _Static_assert(1, "");` | — | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {StaticAssertDecl {Imp '_Bool' <IntegralToBoolean> {IntegerLiteral 'int' 1}, StringLiteral 'NULL TYPE' lvalue ""}}}` |
| `if (i) ; else int x;` | — | `IfStmt has_else {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, NullStmt, DeclStmt {VarDecl x 'int'}}` |
| `switch (i) int x;` | — | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int'}}` |
| `if (i) extern int x;` | — | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int' extern}}` |
| `L: L2: int x;` | `8 X label followed by a declaration is a C23 extension [-Wc23-extensions]` | `LabelStmt 'L' {LabelStmt 'L2' {DeclStmt {VarDecl x 'int'}}}` |
| `if (i) case 1: ;` | `8 E 'case' statement not in switch statement`<br>`16 W if statement has empty body [-Wempty-body]`<br>`16 N put the semicolon on a separate line to silence this warning` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, NullStmt}` |

#### `1-outside`: outside of a loop or `switch`

| input | Clang 18 |
|---|---|
| `case 1: ;` | `1 E 'case' statement not in switch statement` |
| `case 1: i = 1;` | `1 E 'case' statement not in switch statement` |
| `default: ;` | `1 E 'default' statement not in switch statement` |
| `default: i = 1;` | `1 E 'default' statement not in switch statement` |
| `break;` | `1 E 'break' statement not in loop or switch statement` |
| `continue;` | `1 E 'continue' statement not in loop statement` |
| `switch (i) { continue; }` | `14 E 'continue' statement not in loop statement` |
| `if (i) break;` | `8 E 'break' statement not in loop or switch statement` |
| `while (i) { switch (i) { case 1: continue; } }` | — |
| `for (;;) break;` | — |
| `case nope: ;` | `6 E use of undeclared identifier 'nope'`<br>`1 E 'case' statement not in switch statement` |
| `case 1.0: ;` | `1 E 'case' statement not in switch statement` |
| `switch (i) { case 1: { case 2: ; } }` | — |
| `switch (i) { while (j) { case 1: ; break; } }` | — |
| `switch (i) { case 1: switch (j) { case 1: ; default: ; } default: ; }` | — |
| `switch (i) { if (j) { case 1: ; } else default: ; }` | — |
| `for (break; ; ) ;` | `6 E expected expression` |
| `while (i) ; break;` | `13 E 'break' statement not in loop or switch statement` |
| `do break; while (0);` | — |
| `{ break; }` | `3 E 'break' statement not in loop or switch statement` |
| `L: break;` | `4 E 'break' statement not in loop or switch statement` |
| `case 1: case 2: ;` | `1 E 'case' statement not in switch statement`<br>`9 E 'case' statement not in switch statement` |
| `{ case 1: int x; }` | `3 E 'case' statement not in switch statement` |

#### `1-ret-int`: `return` in an `int` function

Wrapper: `int f(int a) {` … `}`.

| input | Clang 18 | tree |
|---|---|---|
| `return;` | `1 D non-void function 'f' should return a value [-Wreturn-type]` | `ReturnStmt` |
| `return 1;` | — | `ReturnStmt {IntegerLiteral 'int' 1}` |
| `return s;` | `8 E returning 'struct S' from a function with incompatible result type 'int'` | `ReturnStmt {RecoveryExpr 'int' contains-errors {Ref 'struct S' lvalue Var 's' 'struct S'}}` |
| `return p;` | `8 D incompatible pointer to integer conversion returning 'int *' from a function with result type 'int'; dereference with * [-Wint-conversion]` | `ReturnStmt {Imp 'int' <PointerToIntegral> {Imp 'int *' <LValueToRValue> {Ref 'int *' lvalue Var 'p' 'int *'}}}` |
| `return 1.5;` | `8 W implicit conversion from 'double' to 'int' changes value from 1.5 to 1 [-Wliteral-conversion]` | `ReturnStmt {Imp 'int' <FloatingToIntegral> {FloatingLiteral 'double' 1.500000e+00}}` |
| `return i, j;` | `8 W left operand of comma operator has no effect [-Wunused-value]` | `ReturnStmt {BinaryOperator 'int' ',' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'j' 'int'}}}` |
| `return fv();` | `8 E returning 'void' from a function with incompatible result type 'int'` | `ReturnStmt {RecoveryExpr 'int' contains-errors {CallExpr 'void' {Imp 'void (*)(void)' <FunctionToPointerDecay> {Ref 'void (void)' Function 'fv' 'void (void)'}}}}` |
| `return (void)0;` | `8 E returning 'void' from a function with incompatible result type 'int'` | `ReturnStmt {RecoveryExpr 'int' contains-errors {CStyleCastExpr 'void' <ToVoid> {IntegerLiteral 'int' 0}}}` |
| `return "x";` | `8 D incompatible pointer to integer conversion returning 'char[2]' from a function with result type 'int' [-Wint-conversion]` | `ReturnStmt {Imp 'int' <PointerToIntegral> {Imp 'char *' <ArrayToPointerDecay> {StringLiteral 'char[2]' lvalue "x"}}}` |
| `return vp;` | `8 D incompatible pointer to integer conversion returning 'void *' from a function with result type 'int' [-Wint-conversion]` | `ReturnStmt {Imp 'int' <PointerToIntegral> {Imp 'void *' <LValueToRValue> {Ref 'void *' lvalue Var 'vp' 'void *'}}}` |
| `return f0;` | `8 D incompatible pointer to integer conversion returning 'int (void)' from a function with result type 'int' [-Wint-conversion]` | `ReturnStmt {Imp 'int' <PointerToIntegral> {Imp 'int (*)(void)' <FunctionToPointerDecay> {Ref 'int (void)' Function 'f0' 'int (void)'}}}` |
| `return arr;` | `8 D incompatible pointer to integer conversion returning 'int[3]' from a function with result type 'int' [-Wint-conversion]` | `ReturnStmt {Imp 'int' <PointerToIntegral> {Imp 'int *' <ArrayToPointerDecay> {Ref 'int[3]' lvalue Var 'arr' 'int[3]'}}}` |
| `return cd;` | — | `ReturnStmt {Imp 'int' <FloatingToIntegral> {Imp 'double' <FloatingComplexToReal> {Imp '_Complex double' <LValueToRValue> {Ref '_Complex double' lvalue Var 'cd' '_Complex double'}}}}` |
| `return nope;` | `8 E use of undeclared identifier 'nope'` | `ReturnStmt {RecoveryExpr '<dependent type>' contains-errors lvalue}` |
| `return { 1 };` | `8 E expected expression` | `(empty)` |
| `return (int){1};` | — | `ReturnStmt {Imp 'int' <LValueToRValue> {CompoundLiteralExpr 'int' lvalue {InitListExpr 'int' {IntegerLiteral 'int' 1}}}}` |
| `return 1` | `9 E expected ';' after return statement` | `ReturnStmt {IntegerLiteral 'int' 1}` |
| `return 1 2;` | `9 E expected ';' after return statement` | `ReturnStmt {IntegerLiteral 'int' 1}; NullStmt` |
| `return 300000000000;` | `8 W implicit conversion from 'long' to 'int' changes value from 300000000000 to -647710720 [-Wconstant-conversion]` | `ReturnStmt {Imp 'int' <IntegralCast> {IntegerLiteral 'long' 300000000000}}` |
| `return i = 1;` | — | `ReturnStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `return i == 1;` | — | `ReturnStmt {BinaryOperator 'int' '==' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, IntegerLiteral 'int' 1}}` |
| `return;;` | `1 D non-void function 'f' should return a value [-Wreturn-type]` | `ReturnStmt; NullStmt` |
| `return ai;` | — | `ReturnStmt {Imp 'int' <AtomicToNonAtomic> {Imp '_Atomic(int)' <LValueToRValue> {Ref '_Atomic(int)' lvalue Var 'ai' '_Atomic(int)'}}}` |
| `return e;` | — | `ReturnStmt {Imp 'int' <IntegralCast> {Imp 'enum E' <LValueToRValue> {Ref 'enum E' lvalue Var 'e' 'enum E'}}}` |
| `return (i == j);` | — | `ReturnStmt {ParenExpr 'int' {BinaryOperator 'int' '==' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'j' 'int'}}}}` |
| `return undefd();` | `8 D call to undeclared function 'undefd'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` | `ReturnStmt {CallExpr 'int' {Imp 'int (*)()' <FunctionToPointerDecay> {Ref 'int ()' Function 'undefd' 'int ()'}}}` |
| `return 5000000000;` | `8 W implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704 [-Wconstant-conversion]` | `ReturnStmt {Imp 'int' <IntegralCast> {IntegerLiteral 'long' 5000000000}}` |
| `return d;` | — | `ReturnStmt {Imp 'int' <FloatingToIntegral> {Imp 'double' <LValueToRValue> {Ref 'double' lvalue Var 'd' 'double'}}}` |
| `return inc;` | `8 E returning 'struct I' from a function with incompatible result type 'int'` | `ReturnStmt {RecoveryExpr 'int' contains-errors {Ref 'struct I' lvalue Var 'inc' 'struct I'}}` |
| `return -1u;` | — | `ReturnStmt {Imp 'int' <IntegralCast> {UnaryOperator 'unsigned int' prefix '-' {IntegerLiteral 'unsigned int' 1}}}` |
| `return &i;` | `8 D incompatible pointer to integer conversion returning 'int *' from a function with result type 'int'; remove & [-Wint-conversion]` | `ReturnStmt {Imp 'int' <PointerToIntegral> {UnaryOperator 'int *' prefix '&' cannot overflow {Ref 'int' lvalue Var 'i' 'int'}}}` |

#### `1-ret-stack`: addresses of local objects returned

The input is the whole file, after the common prelude.

| input | Clang 18 |
|---|---|
| `int *f(void) { int x; return &x; }` | `31 W address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]` |
| `int *f(int x) { return &x; }` | `25 W address of stack memory associated with parameter 'x' returned [-Wreturn-stack-address]` |
| `int *f(void) { static int x; return &x; }` | — |
| `int *f(void) { int a[3]; return a; }` | `33 W address of stack memory associated with local variable 'a' returned [-Wreturn-stack-address]` |
| `int *f(void) { int a[3]; return &a[1]; }` | `34 W address of stack memory associated with local variable 'a' returned [-Wreturn-stack-address]` |
| `int *f(void) { int a[3]; return a + 1; }` | `33 W address of stack memory associated with local variable 'a' returned [-Wreturn-stack-address]` |
| `int *f(void) { struct S t; return &t.a; }` | `36 W address of stack memory associated with local variable 't' returned [-Wreturn-stack-address]` |
| `int *f(void) { int x; int *q = &x; return q; }` | — |
| `int *f(void) { int x; return i ? &x : 0; }` | `35 W address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]` |
| `int *f(void) { int x; return (int *)&x; }` | `38 W address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]` |
| `char *f(void) { int x; return (char *)&x; }` | `40 W address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]` |
| `int *f(void) { int x, y; return i ? &x : &y; }` | `38 W address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]`<br>`43 W address of stack memory associated with local variable 'y' returned [-Wreturn-stack-address]` |
| `int *f(void) { int x; return (0, &x); }` | `35 W address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]`<br>`31 W left operand of comma operator has no effect [-Wunused-value]` |
| `int *f(void) { return (int[]){1, 2}; }` | — |
| `int *f(void) { return &(int){1}; }` | — |
| `struct S *f(void) { return &(struct S){1}; }` | — |
| `int f(void) { int x; return (int)(long)&x; }` | `41 W address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]` |
| `_Bool f(void) { int x; return &x; }` | `32 W address of 'x' will always evaluate to 'true' [-Wpointer-bool-conversion]` |
| `int f(void) { int x; return &x; }` | `29 D incompatible pointer to integer conversion returning 'int *' from a function with result type 'int'; remove & [-Wint-conversion]`<br>`30 W address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]` |
| `void f(void) { int x; return &x; }` | `23 D void function 'f' should not return a value [-Wreturn-type]` |
| `int *f(void) { extern int x; return &x; }` | — |
| `int *f(int a[]) { return a; }` | — |
| `int **f(int a[]) { return &a; }` | `28 W address of stack memory associated with parameter 'a' returned [-Wreturn-stack-address]` |
| `int *f(int n) { int a[n]; return a; }` | `34 W address of stack memory associated with local variable 'a' returned [-Wreturn-stack-address]` |
| `int *f(void) { register int x; return &x; }` | `39 E address of register variable requested` |
| `const char *f(void) { return __func__; }` | — |
| `const char *f(void) { char b[] = "x"; return b; }` | `46 W address of stack memory associated with local variable 'b' returned [-Wreturn-stack-address]` |
| `int *f(void) { int x; return &x + 0; }` | `31 W address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]` |
| `int *f(void) { int a[2][2]; return a[1]; }` | `36 W address of stack memory associated with local variable 'a' returned [-Wreturn-stack-address]` |
| `int *f(void) { int x; int *q; return q = &x; }` | — |
| `int *f(void) { struct S t; struct S *q = &t; return &q->a; }` | — |
| `int *f(void) { int x; return &*&x; }` | `33 W address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]` |
| `void *f(void) { L: return &&L; }` | `27 P use of GNU address-of-label extension [-Wgnu-label-as-value]`<br>`27 W returning address of label, which is local [-Wreturn-stack-address]` |
| `int *f(void) { int a[3]; return 1 + a; }` | `37 W address of stack memory associated with local variable 'a' returned [-Wreturn-stack-address]` |
| `int *f(void) { int x; return __builtin_choose_expr(1, &x, 0); }` | `56 W address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]` |
| `int *f(void) { int x; return ({ &x; }); }` | `31 P use of GNU statement expression extension [-Wgnu-statement-expression]` |
| `int *f(void) { int x; if (0) return &x; return 0; }` | `38 W address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]` |
| `struct A { int *q; } f(void) { int x; return (struct A){&x}; }` | — |
| `_Thread_local int t; int *f(void) { return &t; }` | — |
| `int *f(void) { int x; return ({ int *q = &x; q; }); }` | `31 P use of GNU statement expression extension [-Wgnu-statement-expression]` |
| `int (*f(void))[3] { int a[3]; return &a; }` | `39 W address of stack memory associated with local variable 'a' returned [-Wreturn-stack-address]` |

#### `1-ret-types`: conversions of `return`

The input is the whole file, after the common prelude.

| input | Clang 18 | tree |
|---|---|---|
| `_Bool f(void) { return 2; }` | — | `ReturnStmt {Imp '_Bool' <IntegralToBoolean> {IntegerLiteral 'int' 2}}` |
| `_Bool f(void) { return p; }` | — | `ReturnStmt {Imp '_Bool' <PointerToBoolean> {Imp 'int *' <LValueToRValue> {Ref 'int *' lvalue Var 'p' 'int *'}}}` |
| `_Bool f(void) { return d; }` | — | `ReturnStmt {Imp '_Bool' <FloatingToBoolean> {Imp 'double' <LValueToRValue> {Ref 'double' lvalue Var 'd' 'double'}}}` |
| `_Bool f(void) { return s; }` | `24 E returning 'struct S' from a function with incompatible result type '_Bool'` | `ReturnStmt {RecoveryExpr '_Bool' contains-errors {Ref 'struct S' lvalue Var 's' 'struct S'}}` |
| `_Bool f(void) { return arr; }` | `24 W address of array 'arr' will always evaluate to 'true' [-Wpointer-bool-conversion]` | `ReturnStmt {Imp '_Bool' <PointerToBoolean> {Imp 'int *' <ArrayToPointerDecay> {Ref 'int[3]' lvalue Var 'arr' 'int[3]'}}}` |
| `_Bool f(void) { return i == 1; }` | — | `ReturnStmt {Imp '_Bool' <IntegralToBoolean> {BinaryOperator 'int' '==' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, IntegerLiteral 'int' 1}}}` |
| `_Bool f(void) { return 0.5; }` | `24 W implicit conversion from 'double' to '_Bool' changes value from 0.5 to true [-Wliteral-conversion]` | `ReturnStmt {Imp '_Bool' <FloatingToBoolean> {FloatingLiteral 'double' 5.000000e-01}}` |
| `char f(void) { return 300; }` | `23 W implicit conversion from 'int' to 'char' changes value from 300 to 44 [-Wconstant-conversion]` | `ReturnStmt {Imp 'char' <IntegralCast> {IntegerLiteral 'int' 300}}` |
| `char f(void) { return 'a'; }` | — | `ReturnStmt {Imp 'char' <IntegralCast> {CharacterLiteral 'int' 97}}` |
| `char f(void) { return i; }` | — | `ReturnStmt {Imp 'char' <IntegralCast> {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}}` |
| `char f(void) { return p; }` | `23 D incompatible pointer to integer conversion returning 'int *' from a function with result type 'char' [-Wint-conversion]` | `ReturnStmt {Imp 'char' <PointerToIntegral> {Imp 'int *' <LValueToRValue> {Ref 'int *' lvalue Var 'p' 'int *'}}}` |
| `unsigned f(void) { return -1; }` | — | `ReturnStmt {Imp 'unsigned int' <IntegralCast> {UnaryOperator 'int' prefix '-' {IntegerLiteral 'int' 1}}}` |
| `unsigned f(void) { return -1.0; }` | `27 W implicit conversion of out of range value from 'double' to 'unsigned int' is undefined [-Wliteral-conversion]` | `ReturnStmt {Imp 'unsigned int' <FloatingToIntegral> {UnaryOperator 'double' prefix '-' {FloatingLiteral 'double' 1.000000e+00}}}` |
| `double f(void) { return 1; }` | — | `ReturnStmt {Imp 'double' <IntegralToFloating> {IntegerLiteral 'int' 1}}` |
| `double f(void) { return p; }` | `25 E returning 'int *' from a function with incompatible result type 'double'` | `ReturnStmt {RecoveryExpr 'double' contains-errors {Ref 'int *' lvalue Var 'p' 'int *'}}` |
| `double f(void) { return i; }` | — | `ReturnStmt {Imp 'double' <IntegralToFloating> {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}}` |
| `double f(void) { return cd; }` | — | `ReturnStmt {Imp 'double' <FloatingComplexToReal> {Imp '_Complex double' <LValueToRValue> {Ref '_Complex double' lvalue Var 'cd' '_Complex double'}}}` |
| `int * f(void) { return 0; }` | — | `ReturnStmt {Imp 'int *' <NullToPointer> {IntegerLiteral 'int' 0}}` |
| `int * f(void) { return 1; }` | `24 D incompatible integer to pointer conversion returning 'int' from a function with result type 'int *' [-Wint-conversion]` | `ReturnStmt {Imp 'int *' <IntegralToPointer> {IntegerLiteral 'int' 1}}` |
| `int * f(void) { return vp; }` | — | `ReturnStmt {Imp 'int *' <BitCast> {Imp 'void *' <LValueToRValue> {Ref 'void *' lvalue Var 'vp' 'void *'}}}` |
| `int * f(void) { return cp; }` | `24 X incompatible pointer types returning 'char *' from a function with result type 'int *' [-Wincompatible-pointer-types]` | `ReturnStmt {Imp 'int *' <BitCast> {Imp 'char *' <LValueToRValue> {Ref 'char *' lvalue Var 'cp' 'char *'}}}` |
| `int * f(void) { return &ci; }` | `24 X returning 'const int *' from a function with result type 'int *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]` | `ReturnStmt {Imp 'int *' <NoOp> {UnaryOperator 'const int *' prefix '&' cannot overflow {Ref 'const int' lvalue Var 'ci' 'const int'}}}` |
| `int * f(void) { return arr; }` | — | `ReturnStmt {Imp 'int *' <ArrayToPointerDecay> {Ref 'int[3]' lvalue Var 'arr' 'int[3]'}}` |
| `int * f(void) { return &arr; }` | `24 X incompatible pointer types returning 'int (*)[3]' from a function with result type 'int *' [-Wincompatible-pointer-types]` | `ReturnStmt {Imp 'int *' <BitCast> {UnaryOperator 'int (*)[3]' prefix '&' cannot overflow {Ref 'int[3]' lvalue Var 'arr' 'int[3]'}}}` |
| `int * f(void) { return f0; }` | `24 X incompatible pointer types returning 'int (void)' from a function with result type 'int *' [-Wincompatible-pointer-types]` | `ReturnStmt {Imp 'int *' <BitCast> {Imp 'int (*)(void)' <FunctionToPointerDecay> {Ref 'int (void)' Function 'f0' 'int (void)'}}}` |
| `int * f(void) { return (void *)0; }` | — | `ReturnStmt {Imp 'int *' <NullToPointer> {CStyleCastExpr 'void *' <NullToPointer> {IntegerLiteral 'int' 0}}}` |
| `int * f(void) { return (const int *)p; }` | `24 X returning 'const int *' from a function with result type 'int *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]` | `ReturnStmt {Imp 'int *' <NoOp> {CStyleCastExpr 'const int *' <NoOp> {Imp 'int *' <LValueToRValue> part_of_explicit_cast {Ref 'int *' lvalue Var 'p' 'int *'}}}}` |
| `int * f(void) { return &s; }` | `24 X incompatible pointer types returning 'struct S *' from a function with result type 'int *' [-Wincompatible-pointer-types]` | `ReturnStmt {Imp 'int *' <BitCast> {UnaryOperator 'struct S *' prefix '&' cannot overflow {Ref 'struct S' lvalue Var 's' 'struct S'}}}` |
| `int * f(void) { return (unsigned *)p; }` | `24 X returning 'unsigned int *' from a function with result type 'int *' converts between pointers to integer types with different sign [-Wpointer-sign]` | `ReturnStmt {Imp 'int *' <BitCast> {CStyleCastExpr 'unsigned int *' <BitCast> {Imp 'int *' <LValueToRValue> part_of_explicit_cast {Ref 'int *' lvalue Var 'p' 'int *'}}}}` |
| `void * f(void) { return p; }` | — | `ReturnStmt {Imp 'void *' <BitCast> {Imp 'int *' <LValueToRValue> {Ref 'int *' lvalue Var 'p' 'int *'}}}` |
| `void * f(void) { return &ci; }` | `25 X returning 'const int *' from a function with result type 'void *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]` | `ReturnStmt {Imp 'void *' <BitCast> {UnaryOperator 'const int *' prefix '&' cannot overflow {Ref 'const int' lvalue Var 'ci' 'const int'}}}` |
| `void * f(void) { return f0; }` | `25 P returning 'int (void)' from a function with result type 'void *' converts between void pointer and function pointer [-Wpedantic]` | `ReturnStmt {Imp 'void *' <BitCast> {Imp 'int (*)(void)' <FunctionToPointerDecay> {Ref 'int (void)' Function 'f0' 'int (void)'}}}` |
| `void * f(void) { return 0; }` | — | `ReturnStmt {Imp 'void *' <NullToPointer> {IntegerLiteral 'int' 0}}` |
| `void * f(void) { return i; }` | `25 D incompatible integer to pointer conversion returning 'int' from a function with result type 'void *' [-Wint-conversion]` | `ReturnStmt {Imp 'void *' <IntegralToPointer> {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}}` |
| `const int * f(void) { return p; }` | — | `ReturnStmt {Imp 'const int *' <NoOp> {Imp 'int *' <LValueToRValue> {Ref 'int *' lvalue Var 'p' 'int *'}}}` |
| `const int * f(void) { return &ci; }` | — | `ReturnStmt {UnaryOperator 'const int *' prefix '&' cannot overflow {Ref 'const int' lvalue Var 'ci' 'const int'}}` |
| `struct S f(void) { return s; }` | — | `ReturnStmt {Imp 'struct S' <LValueToRValue> {Ref 'struct S' lvalue Var 's' 'struct S'}}` |
| `struct S f(void) { return s2; }` | — | `ReturnStmt {Imp 'struct S' <LValueToRValue> {Ref 'struct S' lvalue Var 's2' 'struct S'}}` |
| `struct S f(void) { return un; }` | `27 E returning 'union U' from a function with incompatible result type 'struct S'` | `ReturnStmt {RecoveryExpr 'struct S' contains-errors {Ref 'union U' lvalue Var 'un' 'union U'}}` |
| `struct S f(void) { return 0; }` | `27 E returning 'int' from a function with incompatible result type 'struct S'` | `ReturnStmt {RecoveryExpr 'struct S' contains-errors {IntegerLiteral 'int' 0}}` |
| `struct S f(void) { return fs(); }` | — | `ReturnStmt {CallExpr 'struct S' {Imp 'struct S (*)(void)' <FunctionToPointerDecay> {Ref 'struct S (void)' Function 'fs' 'struct S (void)'}}}` |
| `struct S f(void) { return (struct S){1, 2}; }` | — | `ReturnStmt {Imp 'struct S' <LValueToRValue> {CompoundLiteralExpr 'struct S' lvalue {InitListExpr 'struct S' {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}}` |
| `struct S f(void) { return ps; }` | `27 E returning 'struct S *' from a function with incompatible result type 'struct S'; dereference with *` | `ReturnStmt {RecoveryExpr 'struct S' contains-errors {Ref 'struct S *' lvalue Var 'ps' 'struct S *'}}` |
| `struct S f(void) { return *ps; }` | — | `ReturnStmt {Imp 'struct S' <LValueToRValue> {UnaryOperator 'struct S' lvalue prefix '*' cannot overflow {Imp 'struct S *' <LValueToRValue> {Ref 'struct S *' lvalue Var 'ps' 'struct S *'}}}}` |
| `const int f(void) { return 1; }` | — | `ReturnStmt {IntegerLiteral 'int' 1}` |
| `const int f(void) { return ci; }` | — | `ReturnStmt {Imp 'int' <LValueToRValue> {Ref 'const int' lvalue Var 'ci' 'const int'}}` |
| `enum E f(void) { return 1; }` | — | `ReturnStmt {Imp 'enum E' <IntegralCast> {IntegerLiteral 'int' 1}}` |
| `enum E f(void) { return EA; }` | — | `ReturnStmt {Imp 'enum E' <IntegralCast> {Ref 'int' EnumConstant 'EA' 'int'}}` |
| `enum E f(void) { return 7; }` | — | `ReturnStmt {Imp 'enum E' <IntegralCast> {IntegerLiteral 'int' 7}}` |
| `enum E f(void) { return i; }` | — | `ReturnStmt {Imp 'enum E' <IntegralCast> {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}}` |
| `enum E f(void) { return d; }` | — | `ReturnStmt {Imp 'enum E' <FloatingToIntegral> {Imp 'double' <LValueToRValue> {Ref 'double' lvalue Var 'd' 'double'}}}` |
| `enum E f(void) { return (enum F2 { ZZ })ZZ; }` | `25 W implicit conversion from enumeration type 'enum F2' to different enumeration type 'enum E' [-Wenum-conversion]` | `ReturnStmt {Imp 'enum E' <IntegralCast> {CStyleCastExpr 'enum F2' <IntegralCast> {Ref 'int' EnumConstant 'ZZ' 'int'}}}` |
| `_Complex double f(void) { return 1; }` | — | `ReturnStmt {Imp '_Complex double' <FloatingRealToComplex> {Imp 'double' <IntegralToFloating> {IntegerLiteral 'int' 1}}}` |
| `_Complex double f(void) { return cd; }` | — | `ReturnStmt {Imp '_Complex double' <LValueToRValue> {Ref '_Complex double' lvalue Var 'cd' '_Complex double'}}` |
| `int (*f(void))(void) { return f0; }` | — | `ReturnStmt {Imp 'int (*)(void)' <FunctionToPointerDecay> {Ref 'int (void)' Function 'f0' 'int (void)'}}` |
| `int (*f(void))(void) { return &f0; }` | — | `ReturnStmt {UnaryOperator 'int (*)(void)' prefix '&' cannot overflow {Ref 'int (void)' Function 'f0' 'int (void)'}}` |
| `int (*f(void))(void) { return fv; }` | `31 D incompatible function pointer types returning 'void (void)' from a function with result type 'int (*)(void)' [-Wincompatible-function-pointer-types]` | `ReturnStmt {Imp 'int (*)(void)' <BitCast> {Imp 'void (*)(void)' <FunctionToPointerDecay> {Ref 'void (void)' Function 'fv' 'void (void)'}}}` |
| `int (*f(void))(void) { return p; }` | `31 X incompatible pointer types returning 'int *' from a function with result type 'int (*)(void)' [-Wincompatible-pointer-types]` | `ReturnStmt {Imp 'int (*)(void)' <BitCast> {Imp 'int *' <LValueToRValue> {Ref 'int *' lvalue Var 'p' 'int *'}}}` |
| `char * f(void) { return "x"; }` | — | `ReturnStmt {Imp 'char *' <ArrayToPointerDecay> {StringLiteral 'char[2]' lvalue "x"}}` |
| `char * f(void) { return cp; }` | — | `ReturnStmt {Imp 'char *' <LValueToRValue> {Ref 'char *' lvalue Var 'cp' 'char *'}}` |
| `char * f(void) { return L"x"; }` | `25 X incompatible pointer types returning 'int[2]' from a function with result type 'char *' [-Wincompatible-pointer-types]` | `ReturnStmt {Imp 'char *' <BitCast> {Imp 'int *' <ArrayToPointerDecay> {StringLiteral 'int[2]' lvalue L"x"}}}` |
| `char * f(void) { return p; }` | `25 X incompatible pointer types returning 'int *' from a function with result type 'char *' [-Wincompatible-pointer-types]` | `ReturnStmt {Imp 'char *' <BitCast> {Imp 'int *' <LValueToRValue> {Ref 'int *' lvalue Var 'p' 'int *'}}}` |
| `unsigned char * f(void) { return cp; }` | `34 X returning 'char *' from a function with result type 'unsigned char *' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not [-Wpointer-sign]` | `ReturnStmt {Imp 'unsigned char *' <BitCast> {Imp 'char *' <LValueToRValue> {Ref 'char *' lvalue Var 'cp' 'char *'}}}` |
| `unsigned char * f(void) { return "x"; }` | `34 X returning 'char[2]' from a function with result type 'unsigned char *' converts between pointers to integer types where one is of the unique plain 'char' type and the other is not [-Wpointer-sign]` | `ReturnStmt {Imp 'unsigned char *' <BitCast> {Imp 'char *' <ArrayToPointerDecay> {StringLiteral 'char[2]' lvalue "x"}}}` |
| `union U f(void) { return un; }` | — | `ReturnStmt {Imp 'union U' <LValueToRValue> {Ref 'union U' lvalue Var 'un' 'union U'}}` |
| `union U f(void) { return 1; }` | `26 E returning 'int' from a function with incompatible result type 'union U'` | `ReturnStmt {RecoveryExpr 'union U' contains-errors {IntegerLiteral 'int' 1}}` |
| `union U f(void) { return d; }` | `26 E returning 'double' from a function with incompatible result type 'union U'` | `ReturnStmt {RecoveryExpr 'union U' contains-errors {Ref 'double' lvalue Var 'd' 'double'}}` |
| `const char * f(void) { return "x"; }` | — | `ReturnStmt {Imp 'const char *' <NoOp> {Imp 'char *' <ArrayToPointerDecay> {StringLiteral 'char[2]' lvalue "x"}}}` |
| `_Atomic int f(void) { return 1; }` | — | `ReturnStmt {Imp '_Atomic(int)' <NonAtomicToAtomic> {IntegerLiteral 'int' 1}}` |
| `_Atomic(int) f(void) { return ai; }` | — | `ReturnStmt {Imp '_Atomic(int)' <NonAtomicToAtomic> {Imp 'int' <AtomicToNonAtomic> {Imp '_Atomic(int)' <LValueToRValue> {Ref '_Atomic(int)' lvalue Var 'ai' '_Atomic(int)'}}}}` |
| `const void f(void) { return; }` | `13 X function cannot return qualified void type 'const void' [-Wqualified-void-return-type]` | `ReturnStmt` |
| `struct I f(void) { }` | `10 E incomplete result type 'struct I' in function definition`<br>`prelude N forward declaration of 'struct I'` | `(empty)` |
| `struct I f(void) { return inc; }` | `10 E incomplete result type 'struct I' in function definition`<br>`prelude N forward declaration of 'struct I'` | `ReturnStmt {Imp 'struct I' <LValueToRValue> {Ref 'struct I' lvalue Var 'inc' 'struct I'}}` |
| `volatile struct S f(void) { return s; }` | — | `ReturnStmt {Imp 'struct S' <LValueToRValue> {Ref 'struct S' lvalue Var 's' 'struct S'}}` |
| `__attribute__((noreturn)) void f(void) { return; }` | `42 W function 'f' declared 'noreturn' should not return [-Winvalid-noreturn]` | `ReturnStmt` |
| `__attribute__((noreturn)) int f(void) { return 1; }` | `41 W function 'f' declared 'noreturn' should not return [-Winvalid-noreturn]` | `ReturnStmt {IntegerLiteral 'int' 1}` |
| `_Noreturn void f(void) { return; }` | `26 W function 'f' declared 'noreturn' should not return [-Winvalid-noreturn]` | `ReturnStmt` |
| `_Noreturn void f(void) { return fv(); }` | `26 W function 'f' declared 'noreturn' should not return [-Winvalid-noreturn]`<br>`26 P void function 'f' should not return void expression [-Wpedantic]` | `ReturnStmt {CallExpr 'void' {Imp 'void (*)(void)' <FunctionToPointerDecay> {Ref 'void (void)' Function 'fv' 'void (void)'}}}` |
| `int main(void) { return 1 == 1; }` | — | `(no function)` |
| `_Bool main(void) { return 1; }` | `1 E 'main' must return 'int'`<br>gnu17: `1 X return type of 'main' is not 'int' [-Wmain-return-type]`<br>`1 N change return type to 'int'` | `(no function)` |
| `int main(void) { return (_Bool)1; }` | — | `(no function)` |
| `int main(void) { return; }` | `18 D non-void function 'main' should return a value [-Wreturn-type]` | `(no function)` |
| `f(void) { return 1; }` | `1 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]` | `ReturnStmt {IntegerLiteral 'int' 1}` |
| `static f(void) { return; }` | `8 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`18 D non-void function 'f' should return a value [-Wreturn-type]` | `ReturnStmt` |

#### `1-ret-void`: `return` in a `void` function

| input | Clang 18 | tree |
|---|---|---|
| `return;` | — | `ReturnStmt` |
| `return 1;` | `1 D void function 'f' should not return a value [-Wreturn-type]` | `ReturnStmt {Imp 'void' <ToVoid> {IntegerLiteral 'int' 1}}` |
| `return i;` | `1 D void function 'f' should not return a value [-Wreturn-type]` | `ReturnStmt {Imp 'void' <ToVoid> {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}}` |
| `return fv();` | `1 P void function 'f' should not return void expression [-Wpedantic]` | `ReturnStmt {CallExpr 'void' {Imp 'void (*)(void)' <FunctionToPointerDecay> {Ref 'void (void)' Function 'fv' 'void (void)'}}}` |
| `return (void)0;` | `1 P void function 'f' should not return void expression [-Wpedantic]` | `ReturnStmt {CStyleCastExpr 'void' <ToVoid> {IntegerLiteral 'int' 0}}` |
| `return s;` | `1 D void function 'f' should not return a value [-Wreturn-type]` | `ReturnStmt {Imp 'void' <ToVoid> {Imp 'struct S' <LValueToRValue> {Ref 'struct S' lvalue Var 's' 'struct S'}}}` |
| `return p;` | `1 D void function 'f' should not return a value [-Wreturn-type]` | `ReturnStmt {Imp 'void' <ToVoid> {Imp 'int *' <LValueToRValue> {Ref 'int *' lvalue Var 'p' 'int *'}}}` |
| `return nope;` | `8 E use of undeclared identifier 'nope'` | `ReturnStmt {RecoveryExpr '<dependent type>' contains-errors lvalue}` |
| `return d;` | `1 D void function 'f' should not return a value [-Wreturn-type]` | `ReturnStmt {Imp 'void' <ToVoid> {Imp 'double' <LValueToRValue> {Ref 'double' lvalue Var 'd' 'double'}}}` |
| `return i, fv();` | `1 P void function 'f' should not return void expression [-Wpedantic]`<br>`8 W left operand of comma operator has no effect [-Wunused-value]` | `ReturnStmt {BinaryOperator 'void' ',' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CallExpr 'void' {Imp 'void (*)(void)' <FunctionToPointerDecay> {Ref 'void (void)' Function 'fv' 'void (void)'}}}}` |
| `return fs();` | `1 D void function 'f' should not return a value [-Wreturn-type]` | `ReturnStmt {Imp 'void' <ToVoid> {CallExpr 'struct S' {Imp 'struct S (*)(void)' <FunctionToPointerDecay> {Ref 'struct S (void)' Function 'fs' 'struct S (void)'}}}}` |
| `return *vp;` | `8 X ISO C does not allow indirection on operand of type 'void *' [-Wvoid-ptr-dereference]`<br>`1 P void function 'f' should not return void expression [-Wpedantic]` | `ReturnStmt {UnaryOperator 'void' prefix '*' cannot overflow {Imp 'void *' <LValueToRValue> {Ref 'void *' lvalue Var 'vp' 'void *'}}}` |
| `return arr;` | `1 D void function 'f' should not return a value [-Wreturn-type]` | `ReturnStmt {Imp 'void' <ToVoid> {Imp 'int *' <ArrayToPointerDecay> {Ref 'int[3]' lvalue Var 'arr' 'int[3]'}}}` |
| `return i ? fv() : fv();` | `1 P void function 'f' should not return void expression [-Wpedantic]` | `ReturnStmt {ConditionalOperator 'void' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CallExpr 'void' {Imp 'void (*)(void)' <FunctionToPointerDecay> {Ref 'void (void)' Function 'fv' 'void (void)'}}, CallExpr 'void' {Imp 'void (*)(void)' <FunctionToPointerDecay> {Ref 'void (void)' Function 'fv' 'void (void)'}}}}` |
| `return f0;` | `1 D void function 'f' should not return a value [-Wreturn-type]` | `ReturnStmt {Imp 'void' <ToVoid> {Imp 'int (*)(void)' <FunctionToPointerDecay> {Ref 'int (void)' Function 'f0' 'int (void)'}}}` |
| `return ();` | `9 E expected expression` | `(empty)` |

#### `1-switch`: the operand of `switch`

| input | Clang 18 |
|---|---|
| `switch (d) { }` | `1 E statement requires expression of integer type ('double' invalid)` |
| `switch (p) { }` | `1 E statement requires expression of integer type ('int *' invalid)` |
| `switch (s) { }` | `1 E statement requires expression of integer type ('struct S' invalid)` |
| `switch (fv()) { }` | `1 E statement requires expression of integer type ('void' invalid)` |
| `switch (cd) { }` | `1 E statement requires expression of integer type ('_Complex double' invalid)` |
| `switch (b) { }` | `1 W switch condition has boolean value [-Wswitch-bool]` |
| `switch (b) { case 0: ; }` | `1 W switch condition has boolean value [-Wswitch-bool]` |
| `switch (b) { case 0: ; case 1: ; case 2: ; }` | `1 W switch condition has boolean value [-Wswitch-bool]`<br>`39 W overflow converting case value to switch condition type (2 to 0) [-Wswitch]` |
| `switch (ai) { case 1: ; }` | — |
| `switch (c) { case 1: ; }` | — |
| `switch (e) { case EA: case EB: case EC: ; }` | — |
| `switch (l) { case 1: ; }` | — |
| `switch (1) { }` | `9 W no case matching constant switch condition '1'` |
| `switch (1) { case 1: ; }` | — |
| `switch (1) { case 2: ; }` | `9 W no case matching constant switch condition '1'` |
| `switch (1) { default: ; }` | — |
| `switch (2) { case EA: ; }` | `9 W no case matching constant switch condition '2'` |
| `switch (i == 1) { case 1: ; }` | `1 W switch condition has boolean value [-Wswitch-bool]` |
| `switch (i == 1) { }` | `1 W switch condition has boolean value [-Wswitch-bool]` |
| `switch (!i) { case 0: ; }` | `1 W switch condition has boolean value [-Wswitch-bool]` |
| `switch (i && j) { }` | `1 W switch condition has boolean value [-Wswitch-bool]` |
| `switch (i & j) { }` | — |
| `switch (i) ;` | `12 W switch statement has empty body [-Wempty-body]`<br>`12 N put the semicolon on a separate line to silence this warning` |
| `switch (i) case 1: ;` | — |
| `switch (i) i = 1;` | — |
| `switch (i) { i = 1; }` | — |
| `switch (inc) { }` | `1 E statement requires expression of integer type ('struct I' invalid)` |
| `switch (arr) { }` | `1 E statement requires expression of integer type ('int[3]' invalid)` |
| `switch (f0) { }` | `1 E statement requires expression of integer type ('int (void)' invalid)` |
| `switch (i = 1) { }` | — |
| `switch (nope) { case 1: ; case 1: ; }` | `9 E use of undeclared identifier 'nope'` |
| `switch ((_Bool)i) { case 5: ; }` | `1 W switch condition has boolean value [-Wswitch-bool]`<br>`26 W overflow converting case value to switch condition type (5 to 1) [-Wswitch]` |
| `switch (l) { case 1 ? 2 : 3: ; }` | — |

### B.2 Syntax errors and recovery

#### `2-decl-semi`: declarations

| input | Clang 18 | tree |
|---|---|---|
| `int x int y; y = 1;` | `6 E expected ';' at end of declaration` | `DeclStmt {VarDecl x 'int'}; DeclStmt {VarDecl used y 'int'}; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'y' 'int', IntegerLiteral 'int' 1}` |
| `int x ⏎ int y; y = 1;` | `1:6 E expected ';' at end of declaration` | `DeclStmt {VarDecl x 'int'}; DeclStmt {VarDecl used y 'int'}; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'y' 'int', IntegerLiteral 'int' 1}` |
| `int x ⏎ y = 1; i = 1 = 2;` | `1:6 E expected ';' at end of declaration`<br>`2:14 E expression is not assignable` | `DeclStmt {VarDecl x 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `int x ⏎ if (i) j = 1 = 2;` | `1:6 E expected ';' at end of declaration` | `DeclStmt {VarDecl x 'int'}` |
| `int x ⏎ struct S y; y.a = 1 = 2;` | `1:6 E expected ';' at end of declaration`<br>`2:21 E expression is not assignable` | `DeclStmt {VarDecl x 'int'}; DeclStmt {VarDecl used y 'struct S'}; BinaryOperator 'int' contains-errors '=' {MemberExpr 'int' lvalue .a {Ref 'struct S' lvalue Var 'y' 'struct S'}, RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `int x ⏎ typedef int T; T y = 1 = 2;` | `1:6 E expected ';' at end of declaration`<br>`2:24 E expression is not assignable` | `DeclStmt {VarDecl x 'int'}; DeclStmt {TypedefDecl referenced T 'int' {BuiltinType 'int'}}; DeclStmt {VarDecl y 'T':'int' cinit {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `int x = 1 ⏎ i = 2; i = 1 = 2;` | `1:10 E expected ';' at end of declaration`<br>`2:14 E expression is not assignable` | `DeclStmt {VarDecl x 'int' cinit {IntegerLiteral 'int' 1}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `int x; int y ⏎ f1(1); f1(1 = 2);` | `1:13 E expected ';' at end of declaration`<br>`2:13 E expression is not assignable` | `DeclStmt {VarDecl x 'int'}; DeclStmt {VarDecl y 'int'}; CallExpr '<dependent type>' contains-errors {Ref 'int (int)' Function 'f1' 'int (int)', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `int x { i = 1 = 2; } i = 3 = 4;` | `6 E expected ';' at end of declaration`<br>`28 E expression is not assignable` | `DeclStmt {VarDecl x 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 3, IntegerLiteral 'int' 4}}` |
| `int x ⏎ return; i = 1 = 2;` | `1:6 E expected ';' at end of declaration`<br>`2:15 E expression is not assignable` | `DeclStmt {VarDecl x 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `int x ⏎ { i = 1 = 2; } i = 3 = 4;` | `1:6 E expected ';' at end of declaration`<br>`2:22 E expression is not assignable` | `DeclStmt {VarDecl x 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 3, IntegerLiteral 'int' 4}}` |
| `int x ⏎ }` | `1:6 E expected ';' at end of declaration`<br>`end:1 E extraneous closing brace ('}')` | `DeclStmt {VarDecl x 'int'}` |
| `int x, y z; i = 1 = 2;` | `9 E expected ';' at end of declaration`<br>`19 E expression is not assignable` | `DeclStmt {VarDecl x 'int', VarDecl y 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `int x, ⏎ if (i) ; i = 1 = 2;` | `1:6 E expected ';' at end of declaration`<br>`2:8 W if statement has empty body [-Wempty-body]`<br>`2:8 N put the semicolon on a separate line to silence this warning`<br>`2:16 E expression is not assignable` | `DeclStmt {VarDecl x 'int'}; IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, NullStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `int x = , y = 1; y = 2 = 3;` | `9 E expected expression`<br>`24 E expression is not assignable` | `DeclStmt {VarDecl x 'int', VarDecl used y 'int' cinit {IntegerLiteral 'int' 1}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'y' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 2, IntegerLiteral 'int' 3}}` |
| `int = 1, y = 1; y = 2 = 3;` | `5 E expected identifier or '('`<br>`17 E use of undeclared identifier 'y'`<br>`23 E expression is not assignable` | `(empty)` |
| `int x[, y = 1; y = 2 = 3;` | `7 E expected expression`<br>`16 E use of undeclared identifier 'y'`<br>`22 E expression is not assignable` | `DeclStmt {VarDecl invalid x 'int'}` |
| `int x(, y = 1; i = 2 = 3;` | `7 E expected parameter declarator`<br>`9 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`11 E C does not support default arguments`<br>`14 E expected ')'`<br>`6 N to match this '('`<br>`22 E expression is not assignable` | `DeclStmt {FunctionDecl invalid x 'int (int)' {ParmVarDecl invalid y 'int' cinit {RecoveryExpr 'int' contains-errors {IntegerLiteral 'int' 1}}}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 2, IntegerLiteral 'int' 3}}` |
| `int x(int y; i = 2 = 3;` | `12 E expected ')'`<br>`6 N to match this '('`<br>`20 E expression is not assignable` | `DeclStmt {FunctionDecl x 'int (int)' {ParmVarDecl y 'int'}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 2, IntegerLiteral 'int' 3}}` |
| `int *; i = 1 = 2;` | `6 E expected identifier or '('`<br>`14 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `int (; i = 1 = 2;` | `6 E expected identifier or '('`<br>`6 E expected ')'`<br>`5 N to match this '('`<br>`14 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `int (*x; i = 1 = 2;` | `8 E expected ')'`<br>`5 N to match this '('`<br>`16 E expression is not assignable` | `DeclStmt {VarDecl x 'int (*)'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `struct S { int a } x; i = 1 = 2;` | `17 X expected ';' at end of declaration list`<br>`29 E expression is not assignable` | `DeclStmt {RecordDecl struct S definition {FieldDecl a 'int'}, VarDecl x 'struct S'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `struct S { int a; x; i = 1 = 2;` | `19 E type name requires a specifier or qualifier`<br>`22 E type name requires a specifier or qualifier`<br>`23 E expected ';' at end of declaration list`<br>`end:2 E expected ';' after struct`<br>`end:2 E expected '}'`<br>`head:14 N to match this '{'` | `DeclStmt {RecordDecl invalid struct S definition {FieldDecl a 'int', FieldDecl invalid x 'int', FieldDecl invalid i 'int'}}` |
| `struct { ; } x; i = 1 = 2;` | `10 P extra ';' inside a struct [-Wextra-semi]`<br>`1 P empty struct is a GNU extension [-Wgnu-empty-struct]`<br>`23 E expression is not assignable` | `DeclStmt {RecordDecl struct definition, VarDecl x 'struct (unnamed struct at t.c:3:1)':'struct (unnamed at t.c:3:1)'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `enum { A9, , B9 } x; i = 1 = 2;` | `12 E expected identifier`<br>`28 E expression is not assignable` | `DeclStmt {EnumDecl {EnumConstantDecl A9 'int', EnumConstantDecl B9 'int'}, VarDecl x 'enum (unnamed enum at t.c:3:1)':'enum (unnamed at t.c:3:1)'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `int x = (1; i = 1 = 2;` | `11 E expected ')'`<br>`9 N to match this '('`<br>`19 E expression is not assignable` | `DeclStmt {VarDecl x 'int' cinit {IntegerLiteral 'int' 1}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `int x = { 1; i = 1 = 2;` | `12 E expected '}'`<br>`9 N to match this '{'`<br>`20 E expression is not assignable` | `DeclStmt {VarDecl x 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `int x[] = { 1, 2 i = 1 = 2;` | `18 E expected '}'`<br>`11 N to match this '{'` | `DeclStmt {VarDecl x 'int[]'}` |
| `int x[] = { 1 2 }; i = 1 = 2;` | `15 E expected '}'`<br>`11 N to match this '{'`<br>`26 E expression is not assignable` | `DeclStmt {VarDecl x 'int[]'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `int x = 1 2; i = 1 = 2;` | `10 E expected ';' at end of declaration`<br>`20 E expression is not assignable` | `DeclStmt {VarDecl x 'int' cinit {IntegerLiteral 'int' 1}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `typedef int T; T T2 T3; i = 1 = 2;` | `20 E expected ';' at end of declaration`<br>`31 E expression is not assignable` | `DeclStmt {TypedefDecl referenced T 'int' {BuiltinType 'int'}}; DeclStmt {VarDecl T2 'T':'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `unsigned nope x; i = 1 = 2;` | `14 E expected ';' at end of declaration`<br>`24 E expression is not assignable` | `DeclStmt {VarDecl nope 'unsigned int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `nope_t *x = 0; i = 1 = 2;` | `1 E use of undeclared identifier 'nope_t'`<br>`9 E use of undeclared identifier 'x'`<br>`22 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `struct S x y; i = 1 = 2;` | `11 E expected ';' at end of declaration`<br>`21 E expression is not assignable` | `DeclStmt {VarDecl x 'struct S'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `int x static; i = 1 = 2;` | `6 E expected ';' at end of declaration`<br>`7 X declaration does not declare anything [-Wmissing-declarations]`<br>`21 E expression is not assignable` | `DeclStmt {VarDecl x 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |
| `int i const = 1; i = 1 = 2;` | `6 E expected ';' at end of declaration`<br>`13 E expected identifier or '('`<br>`24 E expression is not assignable` | `DeclStmt {VarDecl used i 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}` |

#### `2-eof`: the end of the file

The input is the whole file, after the common prelude.

| input | Clang 18 |
|---|---|
| `void f(void) {` | `15 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { i = 1;` | `22 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { i = 1` | `21 E expected ';' after expression`<br>`21 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { i` | `17 E expected ';' after expression`<br>`17 E expected '}'`<br>`14 N to match this '{'`<br>`16 W expression result unused [-Wunused-value]` |
| `void f(void) { if (i) {` | `24 E expected '}'`<br>`23 N to match this '{'`<br>`24 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { if (i)` | `22 E expected expression`<br>`22 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { if (` | `20 E expected expression`<br>`20 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { if (i` | `21 E expected ')'`<br>`19 N to match this '('`<br>`21 E expected expression`<br>`21 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { int x` | `21 E expected ';' at end of declaration`<br>`21 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { int x =` | `23 E expected expression`<br>`23 E expected ';' at end of declaration`<br>`23 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { int x[` | `22 E expected expression`<br>`22 E expected ';' at end of declaration`<br>`22 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { f1(` | `19 E expected expression`<br>`19 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { do` | `18 E expected expression`<br>`18 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { do ;` | `20 E expected 'while' in do/while loop`<br>`16 N to match this 'do'`<br>`20 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { do ; while` | `26 E expected '(' after 'do/while'`<br>`26 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { do ; while (i)` | `30 E expected ';' after do/while statement`<br>`30 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { for (;;` | `23 E expected expression`<br>`23 E expected ')'`<br>`20 N to match this '('`<br>`23 E expected expression`<br>`23 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { switch (i) { case` | `33 E expected expression`<br>`33 E expected '}'`<br>`27 N to match this '{'`<br>`33 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { switch (i) { case 1` | `35 E expected ':' after 'case'`<br>`35 E expected expression`<br>`35 E expected '}'`<br>`27 N to match this '{'`<br>`35 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { switch (i) { case 1:` | `36 E expected expression`<br>`36 E expected '}'`<br>`27 N to match this '{'`<br>`36 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { L` | `16 E use of undeclared identifier 'L'`<br>`17 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { L:` | `18 E expected expression`<br>`18 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { goto` | `20 E expected identifier`<br>`20 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { goto L` | `22 E expected ';' after goto statement`<br>`22 E expected '}'`<br>`14 N to match this '{'`<br>`21 E use of undeclared label 'L'` |
| `void f(void) { return` | `22 E expected expression`<br>`22 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { return 1` | `16 D void function 'f' should not return a value [-Wreturn-type]`<br>`24 E expected ';' after return statement`<br>`24 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { else` | `16 E expected expression`<br>`20 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { { { {` | `21 E expected '}'`<br>`20 N to match this '{'`<br>`21 E expected '}'`<br>`18 N to match this '{'`<br>`21 E expected '}'`<br>`16 N to match this '{'`<br>`21 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { struct S {` | `26 E expected '}'`<br>`25 N to match this '{'`<br>`16 P empty struct is a GNU extension [-Wgnu-empty-struct]`<br>`26 E expected ';' after struct`<br>`26 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { struct S { int a;` | `33 E expected '}'`<br>`25 N to match this '{'`<br>`33 E expected ';' after struct`<br>`33 E expected '}'`<br>`14 N to match this '{'` |
| `int f(int a) int` | `13 E expected ';' after top level declarator`<br>`17 E expected identifier or '('` |
| `void f(void) { i = 1; /* x` | `23 E unterminated /* comment`<br>`27 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { "abc` | `16 X missing terminating '"' character [-Winvalid-pp-token]`<br>`16 E expected expression`<br>`20 E expected '}'`<br>`14 N to match this '{'` |
| `void f(a` | `8 E unknown type name 'a'`<br>`9 E expected ')'`<br>`7 N to match this '('`<br>`9 E expected function body after function declarator` |
| `void f(a)` | `10 E expected function body after function declarator` |
| `void f(a) int a;` | `17 E expected function body after function declarator` |

#### `2-for`: `for`

| input | Clang 18 | tree |
|---|---|---|
| `for ; i = (1 = 2);` | `5 E expected '(' after 'for'`<br>`14 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for ( i = (1 = 2);` | `14 E expression is not assignable`<br>`end:1 E expected expression`<br>`end:2 E expected expression`<br>`end:2 E expected ')'`<br>`5 N to match this '('`<br>`end:2 E expected expression`<br>`end:2 E expected '}'`<br>`head:14 N to match this '{'` | `(empty)` |
| `for () i = (1 = 2);` | `6 E expected expression`<br>`6 E expected ';' in 'for' statement specifier`<br>`15 E expression is not assignable` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}}` |
| `for () { } i = (1 = 2);` | `6 E expected expression`<br>`6 E expected ';' in 'for' statement specifier`<br>`19 E expression is not assignable` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (;) { } i = (1 = 2);` | `7 E expected ';' in 'for' statement specifier`<br>`20 E expression is not assignable` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (;;) { } i = (1 = 2);` | `21 E expression is not assignable` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (;;;) { } i = (1 = 2);` | `8 E expected expression`<br>`8 E unexpected ';' before ')'`<br>`22 E expression is not assignable` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (i) { } i = (1 = 2);` | `7 E expected ';' in 'for' statement specifier`<br>`7 E expected ';' in 'for' statement specifier`<br>`20 E expression is not assignable`<br>`6 W expression result unused [-Wunused-value]` | `ForStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (i; i) { } i = (1 = 2);` | `10 E expected ';' in 'for' statement specifier`<br>`23 E expression is not assignable`<br>`6 W expression result unused [-Wunused-value]` | `ForStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, <<<NULL>>>, Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (i = 0; i < 3) { } i = (1 = 2);` | `18 E expected ';' in 'for' statement specifier`<br>`31 E expression is not assignable` | `ForStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 0}, <<<NULL>>>, BinaryOperator 'int' '<' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, IntegerLiteral 'int' 3}, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (i = 0) { } i = (1 = 2);` | `11 E expected ';' in 'for' statement specifier`<br>`11 E expected ';' in 'for' statement specifier`<br>`24 E expression is not assignable` | `ForStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 0}, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (i = 0, i < 3; i++) { } i = (1 = 2);` | `23 E expected ';' in 'for' statement specifier`<br>`36 E expression is not assignable`<br>`15 W expression result unused [-Wunused-value]` | `ForStmt {BinaryOperator 'int' ',' {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 0}, BinaryOperator 'int' '<' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, IntegerLiteral 'int' 3}}, <<<NULL>>>, UnaryOperator 'int' postfix '++' {Ref 'int' lvalue Var 'i' 'int'}, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (; ; i++; ) { } i = (1 = 2);` | `13 E unexpected ';' before ')'`<br>`28 E expression is not assignable` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, UnaryOperator 'int' postfix '++' {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (i = 0; i < 3; i++; j++) { } i = (1 = 2);` | `23 E expected ')'`<br>`5 N to match this '('`<br>`28 E expected ';' after expression`<br>`28 E expected expression` | `ForStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 0}, <<<NULL>>>, BinaryOperator 'int' '<' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, IntegerLiteral 'int' 3}, UnaryOperator 'int' postfix '++' {Ref 'int' lvalue Var 'i' 'int'}, NullStmt}; UnaryOperator 'int' postfix '++' {Ref 'int' lvalue Var 'j' 'int'}` |
| `for (int x = 0) { } i = (1 = 2);` | `15 E expected ';' in 'for' statement specifier`<br>`15 E expected ';' in 'for' statement specifier`<br>`28 E expression is not assignable` | `ForStmt {DeclStmt {VarDecl x 'int' cinit {IntegerLiteral 'int' 0}}, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (int x = 0; x < 3) { x++; } i = (1 = 2);` | `22 E expected ';' in 'for' statement specifier`<br>`40 E expression is not assignable` | `ForStmt {DeclStmt {VarDecl used x 'int' cinit {IntegerLiteral 'int' 0}}, <<<NULL>>>, BinaryOperator 'int' '<' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'x' 'int'}, IntegerLiteral 'int' 3}, <<<NULL>>>, CompoundStmt {UnaryOperator 'int' postfix '++' {Ref 'int' lvalue Var 'x' 'int'}}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (int x) { } i = (1 = 2);` | `11 E expected ';' in 'for' statement specifier`<br>`11 E expected ';' in 'for' statement specifier`<br>`24 E expression is not assignable` | `ForStmt {DeclStmt {VarDecl x 'int'}, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (int x = 0, x < 3; x++) { } i = (1 = 2);` | `17 E redefinition of 'x'`<br>`10 N previous definition is here`<br>`19 E expected ';' in 'for' statement specifier`<br>`19 E expected expression`<br>`40 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (int x; ;  i = (1 = 2);` | `23 E expression is not assignable`<br>`27 E expected ')'`<br>`5 N to match this '('` | `ForStmt {DeclStmt {VarDecl x 'int'}, <<<NULL>>>, <<<NULL>>>, BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}, NullStmt}` |
| `for (int x = 0; x; x++ { } i = (1 = 2);` | `24 E expected ')'`<br>`5 N to match this '('` | `ForStmt {DeclStmt {VarDecl used x 'int' cinit {IntegerLiteral 'int' 0}}, <<<NULL>>>, Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'x' 'int'}, UnaryOperator 'int' postfix '++' {Ref 'int' lvalue Var 'x' 'int'}, NullStmt}` |
| `for (i = 0; i < 3; i++ { } i = (1 = 2);` | `24 E expected ')'`<br>`5 N to match this '('` | `ForStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 0}, <<<NULL>>>, BinaryOperator 'int' '<' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, IntegerLiteral 'int' 3}, UnaryOperator 'int' postfix '++' {Ref 'int' lvalue Var 'i' 'int'}, NullStmt}` |
| `for (i = 0 i < 3; i++) { } i = (1 = 2);` | `12 E expected ';' in 'for' statement specifier`<br>`35 E expression is not assignable` | `ForStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 0}, <<<NULL>>>, BinaryOperator 'int' '<' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, IntegerLiteral 'int' 3}, UnaryOperator 'int' postfix '++' {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (i = 0; i < 3 i++) { } i = (1 = 2);` | `19 E expected ';' in 'for' statement specifier`<br>`35 E expression is not assignable` | `ForStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 0}, <<<NULL>>>, BinaryOperator 'int' '<' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, IntegerLiteral 'int' 3}, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (1 +; ; ) { } i = (1 = 2);` | `9 E expected expression`<br>`26 E expression is not assignable` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (; 1 +; ) { } i = (1 = 2);` | `11 E expected expression`<br>`26 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (; ; 1 +) { } i = (1 = 2);` | `13 E expected expression`<br>`26 E expression is not assignable` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (1 = 2; ; ) { } i = (1 = 2);` | `8 E expression is not assignable`<br>`28 E expression is not assignable` | `ForStmt {Imp '<dependent type>' contains-errors <LValueToRValue> {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (; 1 = 2; ) { } i = (1 = 2);` | `10 E expression is not assignable`<br>`28 E expression is not assignable` | `ForStmt {<<<NULL>>>, <<<NULL>>>, RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (; ; 1 = 2) { } i = (1 = 2);` | `12 E expression is not assignable`<br>`28 E expression is not assignable` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, Imp '<dependent type>' contains-errors <LValueToRValue> {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (nope; nope2; nope3) nope4; i = (1 = 2);` | `6 E use of undeclared identifier 'nope'`<br>`12 E use of undeclared identifier 'nope2'`<br>`19 E use of undeclared identifier 'nope3'`<br>`26 E use of undeclared identifier 'nope4'`<br>`40 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (i[1]; i[1]; i[1]) i[1]; i = (1 = 2);` | `7 E subscripted value is not an array, pointer, or vector`<br>`13 E subscripted value is not an array, pointer, or vector`<br>`19 E subscripted value is not an array, pointer, or vector`<br>`25 E subscripted value is not an array, pointer, or vector`<br>`37 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (int x = nope; nope2; nope3) nope4; i = (1 = 2);` | `14 E use of undeclared identifier 'nope'`<br>`20 E use of undeclared identifier 'nope2'`<br>`27 E use of undeclared identifier 'nope3'`<br>`34 E use of undeclared identifier 'nope4'`<br>`48 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (int x = 1 +; x; x) x[1]; i = (1 = 2);` | `17 E expected expression`<br>`26 E subscripted value is not an array, pointer, or vector`<br>`38 E expression is not assignable`<br>`22 W expression result unused [-Wunused-value]` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for i = 0; i < 3; i++) { } i = (1 = 2);` | `5 E expected '(' after 'for'`<br>`14 W relational comparison result unused [-Wunused-comparison]`<br>`22 E expected ';' after expression`<br>`22 E expected expression` | `BinaryOperator 'int' '<' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, IntegerLiteral 'int' 3}; UnaryOperator 'int' postfix '++' {Ref 'int' lvalue Var 'i' 'int'}` |
| `for (i = 0; i < 3; i++)) { } i = (1 = 2);` | `24 E expected expression` | `(empty)` |
| `for { } i = (1 = 2);` | `5 E expected '(' after 'for'` | `(empty)` |
| `for (;;) i = (1 = 2);` | `17 E expression is not assignable` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}}` |
| `for (;;) } i = (1 = 2);` | `10 E expected statement`<br>`12 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`19 E expression is not assignable`<br>`end:1 E extraneous closing brace ('}')` | `(empty)` |
| `for (;;) else ; i = (1 = 2);` | `10 E expected expression`<br>`24 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (,;;) { } i = (1 = 2);` | `6 E expected expression`<br>`7 E expected expression`<br>`22 E expression is not assignable` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (; ; ,) { } i = (1 = 2);` | `10 E expected expression`<br>`11 E expected expression`<br>`24 E expression is not assignable` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (int; int; int) { } i = (1 = 2);` | `6 X declaration does not declare anything [-Wmissing-declarations]`<br>`11 E expected expression`<br>`16 E expected expression`<br>`16 E expected ')'`<br>`5 N to match this '('`<br>`32 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (int x[1 = 2]; ; ) { } i = (1 = 2);` | `14 E expression is not assignable`<br>`35 E expression is not assignable` | `ForStmt {DeclStmt {VarDecl x 'int[<recovery-expr>(1, 2)]'}, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (int x = 0;; int y = 1) { } i = (1 = 2);` | `18 E expected expression`<br>`18 E expected ')'`<br>`5 N to match this '('`<br>`40 E expression is not assignable` | `ForStmt {DeclStmt {VarDecl x 'int' cinit {IntegerLiteral 'int' 0}}, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (return; ; ) { } i = (1 = 2);` | `6 E expected expression`<br>`29 E expression is not assignable` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (i = 0: i < 3; i++) { } i = (1 = 2);` | `11 E expected ';' in 'for' statement specifier`<br>`11 E expected expression`<br>`36 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (int x, ; ; ) { } i = (1 = 2);` | `13 E expected identifier or '('`<br>`30 E expression is not assignable` | `ForStmt {DeclStmt {VarDecl x 'int'}, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for (int x = 1 2; ; ) { } i = (1 = 2);` | `16 E expected ';' in 'for' statement specifier`<br>`19 E expected expression`<br>`19 E unexpected ';' before ')'`<br>`34 E expression is not assignable` | `ForStmt {DeclStmt {VarDecl x 'int' cinit {IntegerLiteral 'int' 1}}, <<<NULL>>>, IntegerLiteral 'int' 2, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `for ({ }; ; ) { } i = (1 = 2);` | `6 E expected expression`<br>`26 E expression is not assignable` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |

#### `2-next`: the next function

The input is the whole file, after the common prelude.

| input | Clang 18 |
|---|---|
| `void f(void) { 1 = 2; } void g(void) { 1 = 2; }` | `18 E expression is not assignable`<br>`42 E expression is not assignable` |
| `void f(void) { i = ; } void g(void) { 1 = 2; }` | `20 E expected expression`<br>`41 E expression is not assignable` |
| `void f(void) { if (i) { } void g(void) { 1 = 2; }` | `40 E function definition is not allowed here`<br>`50 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { i = 1; } } void g(void) { 1 = 2; }` | `25 E extraneous closing brace ('}')`<br>`44 E expression is not assignable` |
| `void f(void) { i = 1; } }; void g(void) { 1 = 2; }` | `25 E extraneous closing brace ('}')`<br>`26 P extra ';' outside of a function [-Wextra-semi]`<br>`45 E expression is not assignable` |
| `void f(void) { ( ; } void g(void) { 1 = 2; }` | `18 E expected expression`<br>`39 E expression is not assignable` |
| `void f(void) { f1(1; } void g(void) { 1 = 2; }` | `20 E expected ')'`<br>`18 N to match this '('`<br>`41 E expression is not assignable` |
| `void f(void) { f1(1,; } void g(void) { 1 = 2; }` | `21 E expected expression`<br>`48 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { f1( } void g(void) { 1 = 2; }` | `20 E expected expression`<br>`45 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { int x[3; } void g(void) { 1 = 2; }` | `23 E expected ']'`<br>`21 N to match this '['`<br>`44 E expression is not assignable` |
| `void f(void) { int x[3 = 1; } void g(void) { 1 = 2; }` | `24 E expression is not assignable`<br>`27 E expected ']'`<br>`21 N to match this '['`<br>`48 E expression is not assignable` |
| `void f(void) { int a[] = { 1, 2 ; } void g(void) { 1 = 2; }` | `33 E unexpected ';' before '}'`<br>`36 E expected ';' at end of declaration`<br>`50 E function definition is not allowed here`<br>`60 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { i = 1; ; void g(void) { 1 = 2; }` | `38 E function definition is not allowed here`<br>`48 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { ]; } void g(void) { 1 = 2; }` | `16 E expected expression`<br>`38 E expression is not assignable` |
| `void f(void) { ); } void g(void) { 1 = 2; }` | `16 E expected expression`<br>`38 E expression is not assignable` |
| `void f(void) { nope x; nope y; } void g(void) { 1 = 2; }` | `16 E use of undeclared identifier 'nope'`<br>`24 E use of undeclared identifier 'nope'`<br>`51 E expression is not assignable` |
| `void f(void) { goto L; } void g(void) { 1 = 2; }` | `21 E use of undeclared label 'L'`<br>`43 E expression is not assignable` |
| `void f(void) { ) } void g(void) { 1 = 2; }` | `16 E expected expression`<br>`37 E expression is not assignable` |
| `void f(void) { nope } void g(void) { 1 = 2; }` | `16 E use of undeclared identifier 'nope'`<br>`40 E expression is not assignable` |
| `void f(void) i = 1; } void g(void) { 1 = 2; }` | `14 E expected function body after function declarator`<br>`21 E extraneous closing brace ('}')`<br>`40 E expression is not assignable` |
| `void f(void) return; } void g(void) { 1 = 2; }` | `14 E expected function body after function declarator`<br>`22 E extraneous closing brace ('}')`<br>`41 E expression is not assignable` |
| `void f(void) if (i) { } void g(void) { 1 = 2; }` | `14 E expected function body after function declarator` |
| `void f(void) int x; { } void g(void) { 1 = 2; }` | `13 E expected ';' after top level declarator`<br>`21 E expected identifier or '('`<br>`42 E expression is not assignable` |
| `void f(void) } void g(void) { 1 = 2; }` | `14 E expected function body after function declarator` |
| `void f(void) = 1; void g(void) { 1 = 2; }` | `6 E illegal initializer (only variables can be initialized)`<br>`36 E expression is not assignable` |
| `void f(void);{ i = 1; } void g(void) { 1 = 2; }` | `14 E expected identifier or '('`<br>`42 E expression is not assignable` |
| `int f(void) { int g2(void) { return 1; } return g2(); } void g(void) { 1 = 2; }` | `28 E function definition is not allowed here`<br>`49 D call to undeclared function 'g2'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`74 E expression is not assignable` |
| `void f(void) { void g2(void) { } i = ; } void g(void) { 1 = 2; }` | `30 E function definition is not allowed here`<br>`38 E expected expression`<br>`59 E expression is not assignable` |
| `void f(void) { int g2(int a) { return 1 } 1 = 2; } void g(void) { 1 = 2; }` | `30 E function definition is not allowed here`<br>`45 E expression is not assignable`<br>`69 E expression is not assignable` |
| `void f(void) { static int g2(void) { } } void g(void) { 1 = 2; }` | `36 E function definition is not allowed here`<br>`59 E expression is not assignable` |
| `void f(void) { int x { 1 }; } void g(void) { 1 = 2; }` | `21 E expected ';' at end of declaration`<br>`48 E expression is not assignable` |
| `void f(void) { struct S t { 1 }; } void g(void) { 1 = 2; }` | `26 E expected ';' at end of declaration`<br>`53 E expression is not assignable` |
| `if (i) { } void g(void) { 1 = 2; }` | `1 E expected identifier or '('`<br>`29 E expression is not assignable` |
| `while (i) ; void g(void) { 1 = 2; }` | `1 E while loop outside of a function`<br>`30 E expression is not assignable` |
| `return 1; void g(void) { 1 = 2; }` | `1 E expected identifier or '('`<br>`28 E expression is not assignable` |
| `for (;;) ; void g(void) { 1 = 2; }` | `1 E expected identifier or '('`<br>`29 E expression is not assignable` |
| `do ; while (i); void g(void) { 1 = 2; }` | `1 E expected identifier or '('`<br>`6 E while loop outside of a function`<br>`34 E expression is not assignable` |
| `switch (i) { } void g(void) { 1 = 2; }` | `1 E expected identifier or '('`<br>`33 E expression is not assignable` |
| `i = 1; void g(void) { 1 = 2; }` | `1 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`25 E expression is not assignable` |
| `f0(); void g(void) { 1 = 2; }` | `1 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`3 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`24 E expression is not assignable` |
| `{ } void g(void) { 1 = 2; }` | `1 E expected identifier or '('`<br>`22 E expression is not assignable` |
| `goto L; void g(void) { 1 = 2; }` | `1 E expected identifier or '('`<br>`26 E expression is not assignable` |
| `L: ; void g(void) { 1 = 2; }` | `1 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`2 E expected ';' after top level declarator`<br>`4 P extra ';' outside of a function [-Wextra-semi]`<br>`23 E expression is not assignable` |
| `break; void g(void) { 1 = 2; }` | `1 E expected identifier or '('`<br>`25 E expression is not assignable` |
| `case 1: ; void g(void) { 1 = 2; }` | `1 E expected identifier or '('`<br>`28 E expression is not assignable` |
| `else ; void g(void) { 1 = 2; }` | `1 E expected identifier or '('`<br>`25 E expression is not assignable` |
| `f1(1); f2(2); void g(void) { 1 = 2; }` | `4 E expected parameter declarator`<br>`4 E expected ')'`<br>`3 N to match this '('`<br>`1 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`3 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`1 W a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration [-Wdeprecated-non-prototype]`<br>`prelude N conflicting prototype is here`<br>`11 E expected parameter declarator`<br>`11 E expected ')'`<br>`10 N to match this '('`<br>`8 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`10 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`32 E expression is not assignable` |
| `void f(void) { L: } void g(void) { 1 = 2; }` | `19 X label at end of compound statement is a C23 extension [-Wc23-extensions]`<br>`38 E expression is not assignable` |
| `void f(void) { " ⏎ ;} void g(void) { 1 = 2; }` | `1:16 X missing terminating '"' character [-Winvalid-pp-token]`<br>`1:16 E expected expression`<br>`2:21 E expression is not assignable` |
| `void f(void) { #if 1 ⏎  } void g(void) { 1 = 2; }` | `1:16 E expected expression`<br>`2:21 E expression is not assignable` |
| `void f(void) { ⏎ #if 1 ⏎  i = 1; ⏎ } ⏎  void g(void) { 1 = 2; }` | `5:19 E expression is not assignable`<br>`2:2 E unterminated conditional directive` |
| `int f(void) { if (i) return 1; else return 2; } } void g(void) { 1 = 2; }` | `49 E extraneous closing brace ('}')`<br>`68 E expression is not assignable` |
| `void f(void) { 1 = 2; 3 = 4; 5 = 6; } int x = 1 +; void g(void) { 1 = 2; }` | `18 E expression is not assignable`<br>`25 E expression is not assignable`<br>`32 E expression is not assignable`<br>`50 E expected expression`<br>`69 E expression is not assignable` |
| `void f(void) { while (i) { if (j) { k = 1; } } void g(void) { 1 = 2; }` | `61 E function definition is not allowed here`<br>`71 E expected '}'`<br>`14 N to match this '{'` |

#### `2-next2`: the next function, more

The input is the whole file.

| input | Clang 18 |
|---|---|
| `void f(void) { if (1) { void g(void) { 1 = 2; } void h(void) { 3 = 4; } int k; int z = "" * 1;` | `38 E function definition is not allowed here`<br>`62 E function definition is not allowed here`<br>`91 E invalid operands to binary expression ('char[1]' and 'int')`<br>`95 E expected '}'`<br>`23 N to match this '{'`<br>`95 E expected '}'`<br>`14 N to match this '{'` |
| `void f(void) { do i = 1; } void g(void) { 1 = 2; }` | `19 E use of undeclared identifier 'i'`<br>`45 E expression is not assignable` |
| `void f(void) { switch (1) { case 1: void g(void) { 1 = 2; }` | `50 E function definition is not allowed here`<br>`60 E expected '}'`<br>`27 N to match this '{'`<br>`60 E expected '}'`<br>`14 N to match this '{'` |

#### `2-paren`: brackets of `if`, `while`, `switch`, `do`

| input | Clang 18 | tree |
|---|---|---|
| `if i) ;; i = (1 = 2);` | `4 E expected '(' after 'if'`<br>`17 E expression is not assignable` | `NullStmt; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if i) j = 1; i = (1 = 2);` | `4 E expected '(' after 'if'`<br>`21 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if i ;; i = (1 = 2);` | `4 E expected '(' after 'if'`<br>`16 E expression is not assignable` | `NullStmt; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if i { } i = (1 = 2);` | `4 E expected '(' after 'if'` | `(empty)` |
| `if (i ;; i = (1 = 2);` | `7 E expected ')'`<br>`4 N to match this '('`<br>`17 E expression is not assignable` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, NullStmt}; NullStmt; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (i j = 1; i = (1 = 2);` | `7 E expected ')'`<br>`4 N to match this '('`<br>`21 E expression is not assignable` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, NullStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (i { } i = (1 = 2);` | `7 E expected ')'`<br>`4 N to match this '('` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, NullStmt}` |
| `if (i)) ;; i = (1 = 2);` | `7 E extraneous ')' after condition, expected a statement`<br>`9 W if statement has empty body [-Wempty-body]`<br>`9 N put the semicolon on a separate line to silence this warning`<br>`19 E expression is not assignable` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, NullStmt}; NullStmt; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (i)) { } i = (1 = 2);` | `7 E extraneous ')' after condition, expected a statement`<br>`20 E expression is not assignable` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if () ;; i = (1 = 2);` | `5 E expected expression`<br>`7 W if statement has empty body [-Wempty-body]`<br>`7 N put the semicolon on a separate line to silence this warning`<br>`17 E expression is not assignable` | `IfStmt {RecoveryExpr '_Bool' contains-errors, NullStmt}; NullStmt; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if () { } i = (1 = 2);` | `5 E expected expression`<br>`18 E expression is not assignable` | `IfStmt {RecoveryExpr '_Bool' contains-errors, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if ;; i = (1 = 2);` | `4 E expected '(' after 'if'`<br>`14 E expression is not assignable` | `NullStmt; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if { } i = (1 = 2);` | `4 E expected '(' after 'if'` | `(empty)` |
| `if (i j) { } i = (1 = 2);` | `7 E expected ')'`<br>`4 N to match this '('`<br>`21 E expression is not assignable` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (i;) { } i = (1 = 2);` | `6 E unexpected ';' before ')'`<br>`20 E expression is not assignable` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (i,) { } i = (1 = 2);` | `7 E expected expression`<br>`20 E expression is not assignable` | `IfStmt {RecoveryExpr '_Bool' contains-errors, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (int x) { } i = (1 = 2);` | `5 E expected expression`<br>`23 E expression is not assignable` | `IfStmt {RecoveryExpr '_Bool' contains-errors, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (int x = 1) { } i = (1 = 2);` | `5 E expected expression`<br>`27 E expression is not assignable` | `IfStmt {RecoveryExpr '_Bool' contains-errors, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (int) { } i = (1 = 2);` | `5 E expected expression`<br>`21 E expression is not assignable` | `IfStmt {RecoveryExpr '_Bool' contains-errors, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (1 +) { } i = (1 = 2);` | `8 E expected expression`<br>`21 E expression is not assignable` | `IfStmt {RecoveryExpr '_Bool' contains-errors, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if ((i) { } i = (1 = 2);` | `9 E expected ')'`<br>`4 N to match this '('` | `IfStmt {Imp 'int' <LValueToRValue> {ParenExpr 'int' lvalue {Ref 'int' lvalue Var 'i' 'int'}}, NullStmt}` |
| `if ((1 = 2)) { } i = (1 = 2);` | `8 E expression is not assignable`<br>`25 E expression is not assignable` | `IfStmt {ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (nope) nope2; i = (1 = 2);` | `5 E use of undeclared identifier 'nope'`<br>`11 E use of undeclared identifier 'nope2'`<br>`25 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (i[1]) nope2; i = (1 = 2);` | `6 E subscripted value is not an array, pointer, or vector`<br>`11 E use of undeclared identifier 'nope2'`<br>`25 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (i[1]) nope2; else nope3; i = (1 = 2);` | `6 E subscripted value is not an array, pointer, or vector`<br>`11 E use of undeclared identifier 'nope2'`<br>`23 E use of undeclared identifier 'nope3'`<br>`37 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (i) ) j = 1; i = (1 = 2);` | `8 E extraneous ')' after condition, expected a statement`<br>`24 E expression is not assignable` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'j' 'int', IntegerLiteral 'int' 1}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (i) else j = 1; i = (1 = 2);` | `8 E expected expression`<br>`27 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (i) else i = (1 = 2);` | `8 E expected expression` | `(empty)` |
| `if (i) { } else i = (1 = 2);` | `24 E expression is not assignable` | `IfStmt has_else {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt, BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}}` |
| `if (i) } i = (1 = 2);` | `8 E expected statement`<br>`10 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`17 E expression is not assignable`<br>`end:1 E extraneous closing brace ('}')` | `(empty)` |
| `if (i) { } else } i = (1 = 2);` | `17 E expected statement`<br>`19 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`26 E expression is not assignable`<br>`end:1 E extraneous closing brace ('}')` | `IfStmt has_else {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt, NullStmt}` |
| `if (i) i = (1 = 2);` | `15 E expression is not assignable` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}}` |
| `while i) { } i = (1 = 2);` | `7 E expected '(' after 'while'` | `(empty)` |
| `while () { } i = (1 = 2);` | `8 E expected expression`<br>`21 E expression is not assignable` | `WhileStmt {RecoveryExpr '_Bool' contains-errors, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `while (i { } i = (1 = 2);` | `10 E expected ')'`<br>`7 N to match this '('` | `WhileStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, NullStmt}` |
| `while ; i = (1 = 2);` | `7 E expected '(' after 'while'`<br>`16 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `while { } i = (1 = 2);` | `7 E expected '(' after 'while'` | `(empty)` |
| `while (i i = (1 = 2);` | `10 E expected ')'`<br>`7 N to match this '('` | `WhileStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, NullStmt}` |
| `while (i) i = (1 = 2);` | `18 E expression is not assignable` | `WhileStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}}` |
| `while (1 +) { } i = (1 = 2);` | `11 E expected expression`<br>`24 E expression is not assignable` | `WhileStmt {RecoveryExpr '_Bool' contains-errors, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `while (i) } i = (1 = 2);` | `11 E expected statement`<br>`13 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`20 E expression is not assignable`<br>`end:1 E extraneous closing brace ('}')` | `(empty)` |
| `while (i)) { } i = (1 = 2);` | `10 E extraneous ')' after condition, expected a statement`<br>`23 E expression is not assignable` | `WhileStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `while (i;) { } i = (1 = 2);` | `9 E unexpected ';' before ')'`<br>`23 E expression is not assignable` | `WhileStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `switch i) { } i = (1 = 2);` | `8 E expected '(' after 'switch'` | `(empty)` |
| `switch () { } i = (1 = 2);` | `9 E expected expression`<br>`22 E expression is not assignable` | `SwitchStmt {RecoveryExpr 'int' contains-errors, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `switch (i { } i = (1 = 2);` | `11 E expected ')'`<br>`8 N to match this '('`<br>`26 W switch statement has empty body [-Wempty-body]`<br>`26 N put the semicolon on a separate line to silence this warning` | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, NullStmt}` |
| `switch ; i = (1 = 2);` | `8 E expected '(' after 'switch'`<br>`17 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `switch { } i = (1 = 2);` | `8 E expected '(' after 'switch'` | `(empty)` |
| `switch (1 +) { case 1: ; case 1: ; } i = (1 = 2);` | `12 E expected expression`<br>`45 E expression is not assignable` | `SwitchStmt {RecoveryExpr 'int' contains-errors, CompoundStmt {CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, NullStmt}, CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, NullStmt}}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `switch (i) } i = (1 = 2);` | `12 E expected statement`<br>`14 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`21 E expression is not assignable`<br>`end:1 E extraneous closing brace ('}')` | `(empty)` |
| `switch (i)) { } i = (1 = 2);` | `11 E extraneous ')' after condition, expected a statement`<br>`24 E expression is not assignable` | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `switch () { case 1: break; } i = (1 = 2);` | `9 E expected expression`<br>`37 E expression is not assignable` | `SwitchStmt {RecoveryExpr 'int' contains-errors, CompoundStmt {CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, BreakStmt}}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `do i = 1; i = (1 = 2);` | `11 E expected 'while' in do/while loop`<br>`1 N to match this 'do'` | `(empty)` |
| `do i = 1; i = 2; i = (1 = 2);` | `11 E expected 'while' in do/while loop`<br>`1 N to match this 'do'`<br>`25 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `do { } i = (1 = 2);` | `8 E expected 'while' in do/while loop`<br>`1 N to match this 'do'` | `(empty)` |
| `do { } i = 2; i = (1 = 2);` | `8 E expected 'while' in do/while loop`<br>`1 N to match this 'do'`<br>`22 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `do { } while; i = (1 = 2);` | `13 E expected '(' after 'do/while'`<br>`22 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `do { } while i; i = (1 = 2);` | `14 E expected '(' after 'do/while'`<br>`24 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `do { } while (); i = (1 = 2);` | `15 E expected expression`<br>`25 E expression is not assignable` | `DoStmt {CompoundStmt, RecoveryExpr '_Bool' contains-errors}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `do { } while (i; i = (1 = 2);` | `16 E expected ')'`<br>`14 N to match this '('`<br>`25 E expression is not assignable` | `DoStmt {CompoundStmt, Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `do { } while (i i = (1 = 2);` | `17 E expected ')'`<br>`14 N to match this '('` | `DoStmt {CompoundStmt, Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}` |
| `do { } while (1 +); i = (1 = 2);` | `18 E expected expression`<br>`28 E expression is not assignable` | `DoStmt {CompoundStmt, RecoveryExpr '_Bool' contains-errors}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `do ; ; while (i); i = (1 = 2);` | `6 E expected 'while' in do/while loop`<br>`1 N to match this 'do'`<br>`26 E expression is not assignable`<br>`17 W while loop has empty body [-Wempty-body]`<br>`17 N put the semicolon on a separate line to silence this warning` | `WhileStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, NullStmt}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `do while (i); i = (1 = 2);` | `15 E expected 'while' in do/while loop`<br>`1 N to match this 'do'` | `(empty)` |
| `do } while (i); i = (1 = 2);` | `4 E expected statement`<br>`6 E while loop outside of a function`<br>`17 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`24 E expression is not assignable`<br>`end:1 E extraneous closing brace ('}')` | `(empty)` |
| `do { } until (i); i = (1 = 2);` | `8 E expected 'while' in do/while loop`<br>`1 N to match this 'do'`<br>`26 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `do { } while (i[1]); i = (1 = 2);` | `16 E subscripted value is not an array, pointer, or vector`<br>`29 E expression is not assignable` | `DoStmt {CompoundStmt, RecoveryExpr '_Bool' contains-errors}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `while (i) else j = 1; i = (1 = 2);` | `11 E expected expression`<br>`30 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (int x; i) { } i = (1 = 2);` | `5 E expected expression`<br>`13 E expected ';' after expression`<br>`13 E expected expression`<br>`12 W expression result unused [-Wunused-value]` | `Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}` |

#### `2-pragma`: pragmas

| input | Clang 18 |
|---|---|
| `#pragma pack(1) ⏎ i = 1;` | — |
| `if (i) ⏎ #pragma pack(1) ⏎ i = 1;` | — |
| `if (i) ⏎ #pragma pack(1) ⏎ ;` | — |
| `struct { char a; ⏎ #pragma pack(1) ⏎ int b; } x;` | — |
| `i = 1 ⏎ #pragma pack(1) ⏎ + 2;` | `1:6 E expected ';' after expression`<br>`3:1 W expression result unused [-Wunused-value]` |
| `#pragma STDC FP_CONTRACT OFF ⏎ i = 1;` | — |
| `i = 1; ⏎ #pragma STDC FP_CONTRACT OFF ⏎ i = 2;` | `2:14 E '#pragma fp_contract' can only appear at file scope or at the start of a compound statement` |
| `int x; ⏎ #pragma STDC FP_CONTRACT OFF ⏎ i = 2;` | `2:14 E '#pragma fp_contract' can only appear at file scope or at the start of a compound statement` |
| `{ ⏎ #pragma STDC FP_CONTRACT OFF ⏎ i = 2; }` | — |
| `#pragma STDC FENV_ACCESS ON ⏎ i = 1;` | — |
| `i = 1; ⏎ #pragma STDC FENV_ACCESS ON ⏎ i = 1;` | `2:14 E '#pragma STDC FENV_ACCESS' can only appear at file scope or at the start of a compound statement` |
| `if (i) ⏎ #pragma STDC FP_CONTRACT OFF ⏎ i = 1;` | `2:14 E '#pragma fp_contract' can only appear at file scope or at the start of a compound statement` |
| `#pragma STDC CX_LIMITED_RANGE ON ⏎ i = 1;` | — |
| `#pragma nope ⏎ i = 1;` | — |
| `#pragma unroll ⏎ for (;;) ;` | — |
| `#pragma unroll ⏎ i = 1;` | `2:1 E expected a for, while, or do-while loop to follow '#pragma unroll'` |
| `#pragma clang loop unroll(disable) ⏎ while (i) { }` | — |
| `#pragma GCC diagnostic push ⏎ i = 1;` | — |
| `#pragma GCC ivdep ⏎ for (;;) ;` | — |
| `#pragma weak nopew ⏎ i = 1;` | `1:14 W weak identifier 'nopew' never declared` |
| `#pragma GCC visibility push(hidden) ⏎ i = 1;` | — |
| `#pragma pack(1) ⏎ }` | `end:1 E extraneous closing brace ('}')` |
| `L: ⏎ #pragma pack(1) ⏎ }` | `3:1 E expected statement`<br>`end:1 E extraneous closing brace ('}')` |
| `_Pragma("pack(1)") struct { char a; int b; } x; _Static_assert(sizeof x == 5, "");` | — |
| `if (i) _Pragma("pack(1)") i = 1; else i = 2;` | — |
| `#pragma redefine_extname nopea nopeb ⏎ i = 1;` | — |
| `#pragma mark x ⏎ i = 1;` | — |

#### `2-semi`: a missing `;`

| input | Clang 18 | tree |
|---|---|---|
| `i = 1 i = (1 = 2);` | `6 E expected ';' after expression`<br>`14 E expression is not assignable` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i = 1 ⏎  i = (1 = 2);` | `1:6 E expected ';' after expression`<br>`2:9 E expression is not assignable` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `f0() i = (1 = 2);` | `5 E expected ';' after expression`<br>`13 E expression is not assignable` | `CallExpr 'int' {Imp 'int (*)(void)' <FunctionToPointerDecay> {Ref 'int (void)' Function 'f0' 'int (void)'}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i i = (1 = 2);` | `2 E expected ';' after expression`<br>`10 E expression is not assignable`<br>`1 W expression result unused [-Wunused-value]` | `Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `return i = (1 = 2);` | `15 E expression is not assignable` | `ReturnStmt {BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}}` |
| `return 1 i = (1 = 2);` | `1 D void function 'f' should not return a value [-Wreturn-type]`<br>`9 E expected ';' after return statement` | `ReturnStmt {Imp 'void' <ToVoid> {IntegerLiteral 'int' 1}}; NullStmt` |
| `break i = (1 = 2);` | `1 E 'break' statement not in loop or switch statement`<br>`14 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `continue i = (1 = 2);` | `1 E 'continue' statement not in loop statement`<br>`17 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `goto L i = (1 = 2);` | `7 E expected ';' after goto statement`<br>`6 E use of undeclared label 'L'` | `GotoStmt 'L'; NullStmt` |
| `do ; while (i) i = (1 = 2);` | `15 E expected ';' after do/while statement` | `DoStmt {NullStmt, Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}; NullStmt` |
| `int x i = (1 = 2);` | `6 E expected ';' at end of declaration` | `DeclStmt {VarDecl x 'int'}` |
| `int x = 1 i = (1 = 2);` | `10 E expected ';' at end of declaration` | `DeclStmt {VarDecl x 'int' cinit {IntegerLiteral 'int' 1}}` |
| `int x ⏎ int y; i = (1 = 2);` | `1:6 E expected ';' at end of declaration`<br>`2:15 E expression is not assignable` | `DeclStmt {VarDecl x 'int'}; DeclStmt {VarDecl y 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `struct S t i = (1 = 2);` | `11 E expected ';' at end of declaration` | `DeclStmt {VarDecl t 'struct S'}` |
| `typedef int T i = (1 = 2);` | `14 E expected ';' at end of declaration` | `DeclStmt {TypedefDecl T 'int' {BuiltinType 'int'}}` |
| `_Static_assert(1, "") i = (1 = 2);` | `22 E expected ';' after '_Static_assert'`<br>`30 E expression is not assignable` | `DeclStmt {StaticAssertDecl {Imp '_Bool' <IntegralToBoolean> {IntegerLiteral 'int' 1}, StringLiteral 'NULL TYPE' lvalue ""}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i = 1 2; i = (1 = 2);` | `6 E expected ';' after expression`<br>`17 E expression is not assignable`<br>`7 W expression result unused [-Wunused-value]` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}; IntegerLiteral 'int' 2; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i = 1 j = 2; i = (1 = 2);` | `6 E expected ';' after expression`<br>`21 E expression is not assignable` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'j' 'int', IntegerLiteral 'int' 2}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i = 1; ; i = (1 = 2);` | `17 E expression is not assignable` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}; NullStmt; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i = 1,; i = (1 = 2);` | `7 E expected expression`<br>`16 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i j; i = (1 = 2);` | `2 E expected ';' after expression`<br>`13 E expression is not assignable`<br>`1 W expression result unused [-Wunused-value]`<br>`3 W expression result unused [-Wunused-value]` | `Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}; Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'j' 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i j k; i = (1 = 2);` | `2 E expected ';' after expression`<br>`4 E expected ';' after expression`<br>`15 E expression is not assignable`<br>`1 W expression result unused [-Wunused-value]`<br>`3 W expression result unused [-Wunused-value]`<br>`5 W expression result unused [-Wunused-value]` | `Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}; Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'j' 'int'}; Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'k' 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i 1; i = (1 = 2);` | `2 E expected ';' after expression`<br>`13 E expression is not assignable`<br>`1 W expression result unused [-Wunused-value]`<br>`3 W expression result unused [-Wunused-value]` | `Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}; IntegerLiteral 'int' 1; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `int x y; i = (1 = 2);` | `6 E expected ';' at end of declaration`<br>`17 E expression is not assignable` | `DeclStmt {VarDecl x 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `int x 1; i = (1 = 2);` | `6 E expected ';' at end of declaration`<br>`17 E expression is not assignable` | `DeclStmt {VarDecl x 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `return 1 2; i = (1 = 2);` | `1 D void function 'f' should not return a value [-Wreturn-type]`<br>`9 E expected ';' after return statement`<br>`20 E expression is not assignable` | `ReturnStmt {Imp 'void' <ToVoid> {IntegerLiteral 'int' 1}}; NullStmt; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `break 1; i = (1 = 2);` | `1 E 'break' statement not in loop or switch statement`<br>`17 E expression is not assignable`<br>`7 W expression result unused [-Wunused-value]` | `IntegerLiteral 'int' 1; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `goto L 1; i = (1 = 2);` | `7 E expected ';' after goto statement`<br>`18 E expression is not assignable`<br>`6 E use of undeclared label 'L'` | `GotoStmt 'L'; NullStmt; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i = 1: i = (1 = 2);` | `6 E expected ';' after expression`<br>`15 E expression is not assignable` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i = 1, j = 2 i = (1 = 2);` | `13 E expected ';' after expression`<br>`21 E expression is not assignable` | `BinaryOperator 'int' ',' {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'j' 'int', IntegerLiteral 'int' 2}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `f0() f0(); i = (1 = 2);` | `5 E expected ';' after expression`<br>`19 E expression is not assignable` | `CallExpr 'int' {Imp 'int (*)(void)' <FunctionToPointerDecay> {Ref 'int (void)' Function 'f0' 'int (void)'}}; CallExpr 'int' {Imp 'int (*)(void)' <FunctionToPointerDecay> {Ref 'int (void)' Function 'f0' 'int (void)'}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `x: y: i = 1 i = (1 = 2);` | `12 E expected ';' after expression`<br>`20 E expression is not assignable` | `LabelStmt 'x' {LabelStmt 'y' {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `"a" i = (1 = 2);` | `4 E expected ';' after expression`<br>`12 E expression is not assignable`<br>`1 W expression result unused [-Wunused-value]` | `Imp 'char *' <ArrayToPointerDecay> {StringLiteral 'char[2]' lvalue "a"}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i++ i = (1 = 2);` | `4 E expected ';' after expression`<br>`12 E expression is not assignable` | `UnaryOperator 'int' postfix '++' {Ref 'int' lvalue Var 'i' 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `{ i = 1 } i = (1 = 2);` | `8 E expected ';' after expression`<br>`18 E expression is not assignable` | `CompoundStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `{ return } i = (1 = 2);` | `10 E expected expression`<br>`19 E expression is not assignable` | `CompoundStmt; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `{ f0() } i = (1 = 2);` | `7 E expected ';' after expression`<br>`17 E expression is not assignable` | `CompoundStmt {CallExpr 'int' {Imp 'int (*)(void)' <FunctionToPointerDecay> {Ref 'int (void)' Function 'f0' 'int (void)'}}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `while (i) i = 1 i = (1 = 2);` | `16 E expected ';' after expression`<br>`24 E expression is not assignable` | `WhileStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (i) i = 1 i = (1 = 2);` | `13 E expected ';' after expression`<br>`21 E expression is not assignable` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (i) i = 1 else j = 2; i = (1 = 2);` | `13 E expected ';' after expression`<br>`33 E expression is not assignable` | `IfStmt has_else {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'j' 'int', IntegerLiteral 'int' 2}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (i) return else j = 2; i = (1 = 2);` | `15 E expected expression`<br>`34 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (i) break else j = 2; i = (1 = 2);` | `8 E 'break' statement not in loop or switch statement`<br>`33 E expression is not assignable` | `IfStmt has_else {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, NullStmt, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'j' 'int', IntegerLiteral 'int' 2}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `enum { A1, B1 } i = (1 = 2);` | `24 E expression is not assignable` | `DeclStmt {EnumDecl {EnumConstantDecl A1 'int', EnumConstantDecl B1 'int'}, VarDecl i 'enum (unnamed enum at t.c:3:1)':'enum (unnamed at t.c:3:1)' cinit {ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}}` |
| `struct Q { int a; } i = (1 = 2);` | `28 E expression is not assignable` | `DeclStmt {RecordDecl struct Q definition {FieldDecl a 'int'}, VarDecl i 'struct Q' cinit {ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}}` |
| `struct Q { int a; } q i = (1 = 2);` | `20 E expected ';' after struct`<br>`21 E unknown type name 'q'`<br>`30 E expression is not assignable` | `DeclStmt {VarDecl invalid i 'int'}` |
| `__asm__("nop") i = (1 = 2);` | `15 E expected ';' after asm statement` | `GCCAsmStmt; NullStmt` |
| `i = 1 } i = (1 = 2);` | `6 E expected ';' after expression`<br>`9 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`16 E expression is not assignable`<br>`end:1 E extraneous closing brace ('}')` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}` |
| `i = 1) i = (1 = 2);` | `6 E expected ';' after expression`<br>`6 E expected expression` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}` |
| `i = 1]; i = (1 = 2);` | `6 E extraneous ']' before ';'`<br>`16 E expression is not assignable` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i = 1) + 2; i = (1 = 2);` | `6 E expected ';' after expression`<br>`6 E expected expression`<br>`20 E expression is not assignable` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `int x = 1) i = (1 = 2);` | `10 E expected ';' at end of declaration` | `DeclStmt {VarDecl x 'int' cinit {IntegerLiteral 'int' 1}}` |
| `int x[3 i = (1 = 2);` | `9 E expected ']'`<br>`6 N to match this '['` | `DeclStmt {VarDecl x 'int[3]'}` |
| `i = (1; i = (1 = 2);` | `7 E expected ')'`<br>`5 N to match this '('`<br>`16 E expression is not assignable` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `f1(1; i = (1 = 2);` | `5 E expected ')'`<br>`3 N to match this '('`<br>`14 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `arr[1; i = (1 = 2);` | `6 E expected ']'`<br>`4 N to match this '['`<br>`15 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `{ i = 1;  i = (1 = 2);` | `18 E expression is not assignable`<br>`end:2 E expected '}'`<br>`head:14 N to match this '{'` | `CompoundStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}, BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}}` |
| `i = 1 int y; i = (1 = 2);` | `6 E expected ';' after expression`<br>`21 E expression is not assignable` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}; DeclStmt {VarDecl y 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i = 1 ⏎ if (j) j = 1; i = (1 = 2);` | `1:6 E expected ';' after expression`<br>`2:22 E expression is not assignable` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}; IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'j' 'int'}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'j' 'int', IntegerLiteral 'int' 1}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |

#### `2-stray`: stray tokens and names

| input | Clang 18 | tree |
|---|---|---|
| `else ; i = (1 = 2);` | `1 E expected expression`<br>`15 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `else i = (1 = 2);` | `1 E expected expression` | `(empty)` |
| `else { } i = (1 = 2);` | `1 E expected expression` | `(empty)` |
| `else i = 1; i = (1 = 2);` | `1 E expected expression`<br>`20 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (i) j = 1; j = 2; else j = 3; i = (1 = 2);` | `22 E expected expression`<br>`41 E expression is not assignable` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'j' 'int', IntegerLiteral 'int' 1}}; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'j' 'int', IntegerLiteral 'int' 2}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `if (i) { } ; else { } i = (1 = 2);` | `14 E expected expression` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt}; NullStmt` |
| `if (i) ;; else ; i = (1 = 2);` | `8 W if statement has empty body [-Wempty-body]`<br>`8 N put the semicolon on a separate line to silence this warning`<br>`11 E expected expression`<br>`25 E expression is not assignable` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, NullStmt}; NullStmt; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `while ; i = (1 = 2);` | `7 E expected '(' after 'while'`<br>`16 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `then i = (1 = 2);` | `1 E use of undeclared identifier 'then'` | `(empty)` |
| `int i = (1 = 2);` | `12 E expression is not assignable` | `DeclStmt {VarDecl i 'int' cinit {ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}}` |
| `int; i = (1 = 2);` | `1 X declaration does not declare anything [-Wmissing-declarations]`<br>`13 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `struct S; i = (1 = 2);` | `18 E expression is not assignable` | `DeclStmt {RecordDecl struct S}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `int else; i = (1 = 2);` | `5 E expected identifier or '('`<br>`18 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `int if; i = (1 = 2);` | `5 E expected identifier or '('`<br>`16 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `int 1; i = (1 = 2);` | `5 E expected identifier or '('`<br>`15 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `*; i = (1 = 2);` | `2 E expected expression`<br>`11 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `* i = (1 = 2);` | `1 E indirection requires pointer operand ('int' invalid)`<br>`10 E expression is not assignable` | `BinaryOperator '<dependent type>' contains-errors '=' {RecoveryExpr '<dependent type>' contains-errors lvalue {Ref 'int' lvalue Var 'i' 'int'}, ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `+; i = (1 = 2);` | `2 E expected expression`<br>`11 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `,; i = (1 = 2);` | `1 E expected expression`<br>`2 E expected expression`<br>`11 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `.; i = (1 = 2);` | `1 E expected expression`<br>`11 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `...; i = (1 = 2);` | `1 E expected expression`<br>`13 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `=; i = (1 = 2);` | `1 E expected expression`<br>`2 E expected expression`<br>`11 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `= 1; i = (1 = 2);` | `1 E expected expression`<br>`13 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `) i = (1 = 2);` | `1 E expected expression` | `(empty)` |
| `) ; i = (1 = 2);` | `1 E expected expression`<br>`12 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `); i = (1 = 2);` | `1 E expected expression`<br>`11 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `)); i = (1 = 2);` | `1 E expected expression`<br>`12 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `] i = (1 = 2);` | `1 E expected expression` | `(empty)` |
| `];  i = (1 = 2);` | `1 E expected expression`<br>`12 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `]; i = (1 = 2);` | `1 E expected expression`<br>`11 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `: i = (1 = 2);` | `1 E expected expression` | `(empty)` |
| `? ; i = (1 = 2);` | `1 E expected expression`<br>`3 E expected expression`<br>`3 E expected ':'`<br>`1 N to match this '?'`<br>`3 E expected expression`<br>`12 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `# i = (1 = 2);` | `3 E invalid preprocessing directive` | `(empty)` |
| ` i = (1 = 2); i = (1 = 2);` | `9 E expression is not assignable`<br>`22 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `1 +; i = (1 = 2);` | `4 E expected expression`<br>`13 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `(; i = (1 = 2);` | `2 E expected expression`<br>`11 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `( i = (1 = 2);` | `10 E expression is not assignable`<br>`14 E expected ')'`<br>`1 N to match this '('` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `[; i = (1 = 2);` | `1 E expected expression` | `(empty)` |
| `[1]; i = (1 = 2);` | `1 E expected expression`<br>`13 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i = ; i = (1 = 2);` | `5 E expected expression`<br>`14 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i = +; i = (1 = 2);` | `6 E expected expression`<br>`15 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i = 1 + ; i = (1 = 2);` | `9 E expected expression`<br>`18 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i + i = (1 = 2);` | `12 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {BinaryOperator 'int' '+' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}, ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `i + } i = (1 = 2);` | `5 E expected expression`<br>`7 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`14 E expression is not assignable`<br>`end:1 E extraneous closing brace ('}')` | `(empty)` |
| `f1(; i = (1 = 2);` | `4 E expected expression`<br>`end:2 E expected '}'`<br>`head:14 N to match this '{'` | `(empty)` |
| `f1(1,; i = (1 = 2);` | `6 E expected expression`<br>`end:2 E expected '}'`<br>`head:14 N to match this '{'` | `(empty)` |
| `f1(1,); i = (1 = 2);` | `6 E expected expression`<br>`16 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `f1(1 2); i = (1 = 2);` | `6 E expected ')'`<br>`3 N to match this '('`<br>`17 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `f1(,1); i = (1 = 2);` | `4 E expected expression`<br>`16 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `(1; i = (1 = 2);` | `3 E expected ')'`<br>`1 N to match this '('`<br>`12 E expression is not assignable`<br>`2 W expression result unused [-Wunused-value]` | `IntegerLiteral 'int' 1; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `(1 + ; i = (1 = 2);` | `6 E expected expression`<br>`15 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `((1); i = (1 = 2);` | `5 E expected ')'`<br>`1 N to match this '('`<br>`14 E expression is not assignable`<br>`3 W expression result unused [-Wunused-value]` | `ParenExpr 'int' {IntegerLiteral 'int' 1}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `p[; i = (1 = 2);` | `3 E expected expression`<br>`3 E expected ']'`<br>`2 N to match this '['`<br>`12 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `p[1; i = (1 = 2);` | `4 E expected ']'`<br>`2 N to match this '['`<br>`13 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `p[1 2]; i = (1 = 2);` | `5 E expected ']'`<br>`2 N to match this '['`<br>`16 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `p[]; i = (1 = 2);` | `3 E expected expression`<br>`13 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `s.; i = (1 = 2);` | `3 E expected identifier`<br>`12 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `s.1; i = (1 = 2);` | `2 E expected ';' after expression`<br>`13 E expression is not assignable`<br>`1 W expression result unused [-Wunused-value]`<br>`2 W expression result unused [-Wunused-value]` | `Imp 'struct S' <LValueToRValue> {Ref 'struct S' lvalue Var 's' 'struct S'}; FloatingLiteral 'double' 1.000000e-01; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `ps->; i = (1 = 2);` | `5 E expected identifier`<br>`14 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `sizeof; i = (1 = 2);` | `7 E expected expression`<br>`16 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `sizeof(; i = (1 = 2);` | `8 E expected expression`<br>`17 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `sizeof(); i = (1 = 2);` | `8 E expected expression`<br>`18 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `(int; i = (1 = 2);` | `5 E expected ')'`<br>`1 N to match this '('`<br>`5 E expected expression`<br>`14 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `(int); i = (1 = 2);` | `6 E expected expression`<br>`15 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `(int) i = (1 = 2);` | `14 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {CStyleCastExpr 'int' <NoOp> {Imp 'int' <LValueToRValue> part_of_explicit_cast {Ref 'int' lvalue Var 'i' 'int'}}, ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `(nope)1; i = (1 = 2);` | `2 E use of undeclared identifier 'nope'`<br>`17 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `case; i = (1 = 2);` | `5 E expected expression`<br>`14 E expression is not assignable` | `NullStmt; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `case 1; i = (1 = 2);` | `7 E expected ':' after 'case'`<br>`1 E 'case' statement not in switch statement`<br>`16 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `case 1 i = (1 = 2);` | `7 E expected ':' after 'case'`<br>`1 E 'case' statement not in switch statement`<br>`15 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `case : ; i = (1 = 2);` | `6 E expected expression`<br>`1 E 'case' statement not in switch statement`<br>`17 E expression is not assignable` | `NullStmt; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `default; i = (1 = 2);` | `8 E expected ':' after 'default'`<br>`17 E expression is not assignable`<br>`1 E 'default' statement not in switch statement` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `default i = (1 = 2);` | `8 E expected ':' after 'default'`<br>`16 E expression is not assignable`<br>`1 E 'default' statement not in switch statement` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `default 1: ; i = (1 = 2);` | `8 E expected ':' after 'default'`<br>`10 E expected ';' after expression`<br>`1 E 'default' statement not in switch statement`<br>`21 E expression is not assignable`<br>`9 W expression result unused [-Wunused-value]` | `IntegerLiteral 'int' 1; NullStmt; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `L i = (1 = 2);` | `1 E use of undeclared identifier 'L'` | `(empty)` |
| `L: i = (1 = 2);` | `11 E expression is not assignable` | `LabelStmt 'L' {BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}}` |
| `L ; i = (1 = 2);` | `1 E use of undeclared identifier 'L'`<br>`12 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `nope; i = (1 = 2);` | `1 E use of undeclared identifier 'nope'`<br>`14 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `nope i = (1 = 2);` | `1 E use of undeclared identifier 'nope'` | `(empty)` |
| `nope x; i = (1 = 2);` | `1 E use of undeclared identifier 'nope'`<br>`16 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `nope x = 1; i = (1 = 2);` | `1 E use of undeclared identifier 'nope'`<br>`20 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `nope *x; i = (1 = 2);` | `1 E use of undeclared identifier 'nope'`<br>`7 E use of undeclared identifier 'x'`<br>`17 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `nope * i; i = (1 = 2);` | `1 E use of undeclared identifier 'nope'`<br>`18 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `nope(1) i; i = (1 = 2);` | `1 D call to undeclared function 'nope'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`8 E expected ';' after expression`<br>`19 E expression is not assignable`<br>`9 W expression result unused [-Wunused-value]` | `CallExpr 'int' {Imp 'int (*)()' <FunctionToPointerDecay> {Ref 'int ()' Function 'nope' 'int ()'}, IntegerLiteral 'int' 1}; Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `undef_t x, y; i = (1 = 2);` | `1 E use of undeclared identifier 'undef_t'`<br>`22 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `int nope; i = (1 = 2);` | `18 E expression is not assignable` | `DeclStmt {VarDecl nope 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `goto 1; i = (1 = 2);` | `6 E expected identifier`<br>`16 E expression is not assignable`<br>`6 W expression result unused [-Wunused-value]` | `IntegerLiteral 'int' 1; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `goto i = (1 = 2);` | `7 E expected ';' after goto statement`<br>`6 E use of undeclared label 'i'` | `GotoStmt 'i'; NullStmt` |
| `goto int; i = (1 = 2);` | `6 E expected identifier`<br>`6 X declaration does not declare anything [-Wmissing-declarations]`<br>`18 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `goto L + 1; i = (1 = 2);` | `7 E expected ';' after goto statement`<br>`20 E expression is not assignable`<br>`6 E use of undeclared label 'L'` | `GotoStmt 'L'; NullStmt; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `while i = (1 = 2);` | `7 E expected '(' after 'while'` | `(empty)` |
| `if i = (1 = 2);` | `4 E expected '(' after 'if'` | `(empty)` |
| `do i = (1 = 2);` | `11 E expression is not assignable`<br>`end:1 E expected 'while' in do/while loop`<br>`1 N to match this 'do'`<br>`end:2 E expected '}'`<br>`head:14 N to match this '{'` | `(empty)` |
| `for i = (1 = 2);` | `5 E expected '(' after 'for'` | `(empty)` |
| `switch i = (1 = 2);` | `8 E expected '(' after 'switch'` | `(empty)` |
| `return +; i = (1 = 2);` | `9 E expected expression`<br>`18 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `return (1; i = (1 = 2);` | `10 E expected ')'`<br>`8 N to match this '('`<br>`1 D void function 'f' should not return a value [-Wreturn-type]`<br>`19 E expression is not assignable` | `ReturnStmt {Imp 'void' <ToVoid> {IntegerLiteral 'int' 1}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `return ); i = (1 = 2);` | `8 E expected expression`<br>`18 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `return ] i = (1 = 2);` | `8 E expected expression` | `(empty)` |
| `break; i = (1 = 2);` | `1 E 'break' statement not in loop or switch statement`<br>`15 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `static i = (1 = 2);` | `8 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`15 E expression is not assignable` | `DeclStmt {VarDecl i 'int' static cinit {ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}}` |
| `static; i = (1 = 2);` | `1 X declaration does not declare anything [-Wmissing-declarations]`<br>`16 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `static x; i = (1 = 2);` | `8 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`18 E expression is not assignable` | `DeclStmt {VarDecl x 'int' static}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `extern; i = (1 = 2);` | `1 X declaration does not declare anything [-Wmissing-declarations]`<br>`16 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `_Noreturn; i = (1 = 2);` | `1 E '_Noreturn' can only appear on functions`<br>`1 X declaration does not declare anything [-Wmissing-declarations]`<br>`19 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `inline; i = (1 = 2);` | `1 E 'inline' can only appear on functions`<br>`1 X declaration does not declare anything [-Wmissing-declarations]`<br>`16 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `const x; i = (1 = 2);` | `7 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`17 E expression is not assignable` | `DeclStmt {VarDecl x 'const int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `const; i = (1 = 2);` | `1 X declaration does not declare anything [-Wmissing-declarations]`<br>`15 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `auto x; i = (1 = 2);` | `6 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`16 E expression is not assignable` | `DeclStmt {VarDecl x 'int' auto}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `register; i = (1 = 2);` | `1 X declaration does not declare anything [-Wmissing-declarations]`<br>`18 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `signed; i = (1 = 2);` | `1 X declaration does not declare anything [-Wmissing-declarations]`<br>`16 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `x = y = z; i = (1 = 2);` | `1 E use of undeclared identifier 'x'`<br>`5 E use of undeclared identifier 'y'`<br>`9 E use of undeclared identifier 'z'`<br>`19 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `typedef; i = (1 = 2);` | `1 X typedef requires a name [-Wmissing-declarations]`<br>`17 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `_Alignas(8); i = (1 = 2);` | `1 X declaration does not declare anything [-Wmissing-declarations]`<br>`21 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `_Static_assert; i = (1 = 2);` | `15 E expected '('`<br>`24 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `_Static_assert(; i = (1 = 2);` | `16 E expected expression`<br>`25 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `_Static_assert(0, "a"); i = (1 = 2);` | `16 E static assertion failed: a`<br>`32 E expression is not assignable` | `DeclStmt {StaticAssertDecl {Imp '_Bool' <IntegralToBoolean> {IntegerLiteral 'int' 0}, StringLiteral 'NULL TYPE' lvalue "a"}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `_Static_assert(i, "a"); i = (1 = 2);` | `16 E static assertion expression is not an integral constant expression`<br>`32 E expression is not assignable` | `DeclStmt {StaticAssertDecl {Imp '_Bool' <IntegralToBoolean> {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}, StringLiteral 'NULL TYPE' lvalue "a"}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `_Static_assert(1); i = (1 = 2);` | `17 X '_Static_assert' with no message is a C23 extension [-Wc23-extensions]`<br>`27 E expression is not assignable` | `DeclStmt {StaticAssertDecl {Imp '_Bool' <IntegralToBoolean> {IntegerLiteral 'int' 1}, <<<NULL>>>}}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `__attribute__((unused)); i = (1 = 2);` | `16 E 'unused' attribute cannot be applied to a statement`<br>`33 E expression is not assignable` | `NullStmt; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `__extension__; i = (1 = 2);` | `14 E expected expression`<br>`23 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `__extension__ int x; i = (1 = 2);` | `29 E expression is not assignable` | `DeclStmt {VarDecl x 'int'}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `__extension__ x; i = (1 = 2);` | `15 E use of undeclared identifier 'x'`<br>`25 E expression is not assignable` | `UnaryOperator '<dependent type>' contains-errors lvalue prefix '__extension__' cannot overflow {RecoveryExpr '<dependent type>' contains-errors lvalue}; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `/ 2; i = (1 = 2);` | `1 E expected expression`<br>`13 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `&& L; i = (1 = 2);` | `1 P use of GNU address-of-label extension [-Wgnu-label-as-value]`<br>`14 E expression is not assignable`<br>`4 E use of undeclared label 'L'`<br>`1 W expression result unused [-Wunused-value]` | `AddrLabelExpr 'void *' L; BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `&&; i = (1 = 2);` | `3 E expected identifier`<br>`12 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `->a; i = (1 = 2);` | `1 E expected expression`<br>`13 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `<<<; i = (1 = 2);` | `1 E expected expression`<br>`3 E expected expression`<br>`4 E expected expression`<br>`13 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `"abc" "def; i = (1 = 2);` | `7 X missing terminating '"' character [-Winvalid-pp-token]`<br>`6 E expected ';' after expression`<br>`7 E expected expression`<br>`1 W expression result unused [-Wunused-value]` | `Imp 'char *' <ArrayToPointerDecay> {StringLiteral 'char[4]' lvalue "abc"}` |
| `'a; i = (1 = 2);` | `1 X missing terminating ' character [-Winvalid-pp-token]`<br>`1 E expected expression` | `(empty)` |
| `` `; i = (1 = 2); `` | `1 E expected expression`<br>`11 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `\; i = (1 = 2);` | `1 E expected expression`<br>`11 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |
| `$x; i = (1 = 2);` | `1 P '$' in identifier [-Wdollar-in-identifier-extension]`<br>`1 E use of undeclared identifier '$x'`<br>`12 E expression is not assignable` | `BinaryOperator 'int' contains-errors '=' {Ref 'int' lvalue Var 'i' 'int', ParenExpr '<dependent type>' contains-errors lvalue {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}}}` |

### B.3 Declarations in blocks

#### `3-implicit`: implicit declarations of functions

The input is the whole file.

| input | Clang 18 |
|---|---|
| `void f(void) { g(); }` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { g(1); g(); }` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { g(); } void h(void) { g(); }` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`38 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { g(); } int g(void) { return 1; }` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { g(); } int g(int a) { return 1; }` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { g(1); } int g(int a) { return 1; }` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { g(1); } int g(float a) { return 1; }` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`28 E conflicting types for 'g'`<br>`16 N previous implicit declaration is here` |
| `void f(void) { g(); } void g(void) { }` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`28 E conflicting types for 'g'`<br>`16 N previous implicit declaration is here` |
| `void f(void) { g(); } static int g(void) { return 1; }` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`34 E static declaration of 'g' follows non-static declaration`<br>`16 N previous implicit declaration is here` |
| `void f(void) { g(); } float g(void);` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`29 E conflicting types for 'g'`<br>`16 N previous implicit declaration is here` |
| `void f(void) { g(); } int g;` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`27 E redefinition of 'g' as different kind of symbol`<br>`16 N previous definition is here` |
| `void f(void) { { g(); } g(); }` | `18 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`25 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { g(); int g; }` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`25 E redefinition of 'g' as different kind of symbol`<br>`16 N previous definition is here` |
| `void f(void) { int g; g(); }` | `24 E called object type 'int' is not a function or function pointer` |
| `void f(void) { { g(); } int g = 1; g++; }` | `18 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { g; }` | `16 E use of undeclared identifier 'g'` |
| `void f(void) { g(); g; }` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`21 W expression result unused [-Wunused-value]` |
| `void f(void) { &g; }` | `17 E use of undeclared identifier 'g'` |
| `void f(void) { int x = g(); }` | `24 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { char *x = g(); }` | `26 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`22 D incompatible integer to pointer conversion initializing 'char *' with an expression of type 'int' [-Wint-conversion]` |
| `void f(void) { struct S { int a; } x = g(); }` | `40 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`36 E initializing 'struct S' with an expression of incompatible type 'int'` |
| `void f(void) { g().a; }` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`19 E member reference base type 'int' is not a structure or union` |
| `void f(void) { g(nope); }` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`18 E use of undeclared identifier 'nope'` |
| `void f(void) { (g)(); }` | `17 E use of undeclared identifier 'g'` |
| `void f(void) { g(g()); }` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { sizeof(g()); }` | `23 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`16 W expression result unused [-Wunused-value]` |
| `void f(void) { printf("x"); }` | `16 D call to undeclared library function 'printf' with type 'int (const char *, ...)'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`16 N include the header <stdio.h> or explicitly provide a declaration for 'printf'` |
| `void f(void) { malloc(1); }` | `16 D call to undeclared library function 'malloc' with type 'void *(unsigned long)'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`16 N include the header <stdlib.h> or explicitly provide a declaration for 'malloc'` |
| `void f(void) { char *x = malloc(1); }` | `26 D call to undeclared library function 'malloc' with type 'void *(unsigned long)'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`26 N include the header <stdlib.h> or explicitly provide a declaration for 'malloc'` |
| `void f(void) { strlen("a"); }` | `16 D call to undeclared library function 'strlen' with type 'unsigned long (const char *)'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`16 N include the header <string.h> or explicitly provide a declaration for 'strlen'` |
| `void f(void) { memcpy(0, 0, 0); }` | `16 D call to undeclared library function 'memcpy' with type 'void *(void *, const void *, unsigned long)'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`16 N include the header <string.h> or explicitly provide a declaration for 'memcpy'` |
| `void f(void) { exit(1); }` | `16 D call to undeclared library function 'exit' with type 'void (int) __attribute__((noreturn))'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`16 N include the header <stdlib.h> or explicitly provide a declaration for 'exit'` |
| `void f(void) { abort(); }` | `16 D call to undeclared library function 'abort' with type 'void (void) __attribute__((noreturn))'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`16 N include the header <stdlib.h> or explicitly provide a declaration for 'abort'` |
| `void f(void) { fopen("a", "b"); }` | `16 D call to undeclared function 'fopen'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`16 W declaration of built-in function 'fopen' requires inclusion of the header <stdio.h> [-Wbuiltin-requires-header]` |
| `void f(void) { __builtin_nope(1); }` | `16 D use of unknown builtin '__builtin_nope' [-Wimplicit-function-declaration]` |
| `void f(void) { typedef int g; g(); }` | `33 E expected identifier or '('` |
| `void f(void) { typedef int g; g(x); x = 1; }` | — |
| `void f(void) { g(1); } int g();` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`29 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]` |
| `void f(void) { g(); } int g(int, ...);` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`27 E conflicting types for 'g'`<br>`16 N previous implicit declaration is here` |
| `int first(void); void f(void) { firts(); }` | `33 D call to undeclared function 'firts'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { g(); } int x = g();` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`31 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`31 E initializer element is not a compile-time constant` |
| `void f(void) { static int x = g(); }` | `31 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`31 E initializer element is not a compile-time constant` |
| `void f(void) { extern int g(void); } void h(void) { g(); }` | `53 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { if (g()) { } g(); }` | `20 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { for (g(); ; ) ; } void h(void) { extern int g(int); }` | `21 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { g(1, 2.0f, (char)1); }` | `16 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(int (*p)[g()]) { g(); }` | `17 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { setjmp(0); }` | `16 D call to undeclared function 'setjmp'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { alloca(3); }` | `16 D call to undeclared function 'alloca'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { pow(1, 2); }` | `16 D call to undeclared library function 'pow' with type 'double (double, double)'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`16 N include the header <math.h> or explicitly provide a declaration for 'pow'` |

#### `3-linkage`: linkage

The input is the whole file.

| input | Clang 18 |
|---|---|
| `static int x; void f(void) { extern int x; }` | — |
| `int x; void f(void) { extern int x; x = 1; }` | — |
| `extern int x; void f(void) { extern int x; }` | — |
| `int x; void f(void) { extern float x; }` | `36 E redeclaration of 'x' with a different type: 'float' vs 'int'`<br>`5 N previous definition is here` |
| `static int x; void f(void) { extern float x; }` | `43 E redeclaration of 'x' with a different type: 'float' vs 'int'`<br>`12 N previous definition is here` |
| `void f(void) { extern int x; } float x;` | `38 E redefinition of 'x' with a different type: 'float' vs 'int'`<br>`27 N previous declaration is here` |
| `void f(void) { extern int x; } int x;` | — |
| `void f(void) { extern int x; } static int x;` | `43 E static declaration of 'x' follows non-static declaration`<br>`27 N previous declaration is here` |
| `void f(void) { extern int x; } extern int x;` | — |
| `void f(void) { extern int x; } void g(void) { extern float x; }` | `60 E redeclaration of 'x' with a different type: 'float' vs 'int'`<br>`27 N previous declaration is here` |
| `void f(void) { { extern int x; } { extern float x; } }` | `49 E redeclaration of 'x' with a different type: 'float' vs 'int'`<br>`29 N previous declaration is here` |
| `void f(void) { extern int x; extern float x; }` | `43 E redeclaration of 'x' with a different type: 'float' vs 'int'`<br>`27 N previous declaration is here` |
| `void f(void) { extern int x; extern int x; }` | — |
| `void f(void) { extern int x; { extern int x; } }` | — |
| `void f(void) { extern int x; { extern float x; } }` | `45 E redeclaration of 'x' with a different type: 'float' vs 'int'`<br>`27 N previous declaration is here` |
| `void f(void) { int x; extern int x; }` | `34 E extern declaration of 'x' follows non-extern declaration`<br>`20 N previous definition is here` |
| `void f(void) { extern int x; int x; }` | `34 E non-extern declaration of 'x' follows extern declaration`<br>`27 N previous declaration is here` |
| `void f(void) { static int x; extern int x; }` | `41 E non-static declaration of 'x' follows static declaration`<br>`27 N previous definition is here` |
| `void f(void) { extern int x; static int x; }` | `41 E static declaration of 'x' follows non-static declaration`<br>`27 N previous declaration is here` |
| `void f(void) { int x; { extern int x; } }` | — |
| `static int x; void f(void) { int x; { extern int x; } }` | — |
| `int x; void f(void) { int x; { extern int x; } }` | — |
| `int x; void f(void) { float x; { extern float x; } }` | `47 E redeclaration of 'x' with a different type: 'float' vs 'int'`<br>`5 N previous definition is here` |
| `static int x; void f(void) { extern int x; { int x; { extern int x; } } }` | — |
| `void f(void) { int x; { extern int x; } } static int x;` | `54 E static declaration of 'x' follows non-static declaration`<br>`36 N previous declaration is here` |
| `void f(void) { static int x; { extern int x; x = 1; } }` | — |
| `void f(int x) { extern int x; }` | `28 E extern declaration of 'x' follows non-extern declaration`<br>`12 N previous definition is here` |
| `void f(int x) { { extern int x; } } float x;` | `43 E redefinition of 'x' with a different type: 'float' vs 'int'`<br>`30 N previous declaration is here` |
| `void f(void) { typedef int x; { extern int x; } }` | — |
| `typedef int x; void f(void) { extern int x; }` | — |
| `void f(void) { extern int x; } typedef int x;` | — |
| `void f(void) { extern int x; } int x(void);` | `36 E redefinition of 'x' as different kind of symbol`<br>`27 N previous definition is here` |
| `void f(void) { extern int x; } enum { x };` | — |
| `enum { x }; void f(void) { extern int x; }` | — |
| `int x(void); void f(void) { extern int x; }` | `40 E redefinition of 'x' as different kind of symbol`<br>`5 N previous definition is here` |
| `void f(void) { extern int x[]; } int x[3];` | — |
| `int x[3]; void f(void) { extern int x[]; sizeof x; }` | `42 W expression result unused [-Wunused-value]` |
| `extern int x[]; void f(void) { extern int x[3]; sizeof x; } int y = sizeof x;` | `49 W expression result unused [-Wunused-value]`<br>`76 E invalid application of 'sizeof' to an incomplete type 'int[]'` |
| `void f(void) { extern int x[3]; } extern int x[]; int y = sizeof x;` | `66 E invalid application of 'sizeof' to an incomplete type 'int[]'` |
| `void f(void) { extern int x[3]; } extern int x[4];` | `46 E redeclaration of 'x' with a different type: 'int[4]' vs 'int[3]'`<br>`27 N previous declaration is here` |
| `void f(void) { extern int x[3]; { extern int x[]; int y = sizeof x; } }` | — |
| `void f(void) { extern int x[]; { extern int x[3]; } int y = sizeof x; }` | `68 E invalid application of 'sizeof' to an incomplete type 'int[]'` |
| `void f(void) { extern _Thread_local int x; } int x;` | `50 E non-thread-local declaration of 'x' follows thread-local declaration`<br>`41 N previous declaration is here` |
| `_Thread_local int x; void f(void) { extern int x; }` | `48 E non-thread-local declaration of 'x' follows thread-local declaration`<br>`19 N previous definition is here` |
| `void f(void) { extern const int x; } int x;` | `42 E redefinition of 'x' with a different type: 'int' vs 'const int'`<br>`33 N previous declaration is here` |
| `struct Q *x; void f(void) { struct Q; extern struct Q *x; }` | `56 E redeclaration of 'x' with a different type: 'struct Q *' vs 'struct Q *'`<br>`11 N previous definition is here` |
| `void f(void) { struct Q { int a; }; extern struct Q x; } struct Q { int a; }; struct Q x;` | `88 E redefinition of 'x' with a different type: 'struct Q' vs 'struct Q'`<br>`53 N previous declaration is here` |
| `void f(void) { extern int x; } int x = 1; int x = 2;` | `47 E redefinition of 'x'`<br>`36 N previous definition is here` |
| `int x = 1; void f(void) { extern int x; }` | — |
| `static int x; void f(void) { extern int x; x = 1; } int x;` | `57 E non-static declaration of 'x' follows static declaration`<br>`12 N previous definition is here` |
| `void f(void) { extern int f; }` | `27 E redefinition of 'f' as different kind of symbol`<br>`6 N previous definition is here` |
| `void f(void) { int f = 1; f++; } void g(void) { f(); }` | — |
| `void f(void) { x = 1; } int x;` | `16 E use of undeclared identifier 'x'` |
| `void f(void) { extern int x; } void g(void) { x = 1; }` | `47 E use of undeclared identifier 'x'` |
| `void f(void) { extern int x __attribute__((aligned(32))); } int x;` | — |
| `int x; void f(void) { for (int x = 0; ; ) { extern int x; } }` | — |
| `void f(void) { int g(void); } float g(void);` | `37 E conflicting types for 'g'`<br>`20 N previous declaration is here` |
| `void f(void) { int g(void); } int g(void) { return 1; }` | — |
| `void f(void) { int g(void); } static int g(void) { return 1; }` | `42 E static declaration of 'g' follows non-static declaration`<br>`20 N previous declaration is here` |
| `static int g(void); void f(void) { int g(void); g(); } int g(void) { return 1; }` | — |
| `static int g(void); void f(void) { extern int g(void); }` | — |
| `void f(void) { int g(void); { int g(int); } }` | `35 E conflicting types for 'g'`<br>`20 N previous declaration is here` |
| `void f(void) { { int g(void); } { int g(int); } }` | `39 E conflicting types for 'g'`<br>`22 N previous declaration is here` |
| `void f(void) { int g(void); int g(int); }` | `33 E conflicting types for 'g'`<br>`20 N previous declaration is here` |
| `void f(void) { int g(void); int g(void); }` | — |
| `void f(void) { int g(void); int g; }` | `33 E redefinition of 'g' as different kind of symbol`<br>`20 N previous definition is here` |
| `void f(void) { int g; int g(void); }` | `27 E redefinition of 'g' as different kind of symbol`<br>`20 N previous definition is here` |
| `void f(void) { int g; { int g(void); g(); } } float g(void);` | `53 E conflicting types for 'g'`<br>`29 N previous declaration is here` |
| `static int g(void); void f(void) { int g; { int g(void); g(); } }` | `12 W function 'g' has internal linkage but is not defined [-Wundefined-internal]`<br>`58 N used here` |
| `static int g; void f(void) { int g(void); }` | `34 E redefinition of 'g' as different kind of symbol`<br>`12 N previous definition is here` |
| `int g; void f(void) { int g(void); }` | `27 E redefinition of 'g' as different kind of symbol`<br>`5 N previous definition is here` |
| `typedef int g; void f(void) { int g(void); }` | — |
| `void f(void) { int g(); } int g(int a) { return a; }` | `21 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`20 W a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition [-Wdeprecated-non-prototype]`<br>`31 N conflicting prototype is here` |
| `void f(void) { int g(); g(1); } int g(int a, int b) { return a; }` | `21 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`26 W passing arguments to 'g' without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`20 W a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition [-Wdeprecated-non-prototype]`<br>`37 N conflicting prototype is here` |
| `int g(int); void f(void) { int g(); g(); }` | `33 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`32 W a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration [-Wdeprecated-non-prototype]`<br>`5 N conflicting prototype is here`<br>`39 E too few arguments to function call, expected 1, have 0`<br>`32 N 'g' declared here` |
| `void f(void) { int g(int); } int g(); void h(void) { g(); }` | `35 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`34 W a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration [-Wdeprecated-non-prototype]`<br>`20 N conflicting prototype is here` |
| `void f(void) { int g(int); } void h(void) { g(1); }` | `45 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |
| `void f(void) { int g(int); } void h(void) { g(); }` | `45 D call to undeclared function 'g'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`47 E too few arguments to function call, expected 1, have 0`<br>`20 N 'g' declared here` |
| `void f(void) { int g(int); } void h(void) { extern int g(); g(); }` | `57 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`56 W a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a previous declaration [-Wdeprecated-non-prototype]`<br>`20 N conflicting prototype is here` |
| `void f(void) { int f(void); }` | `20 E conflicting types for 'f'`<br>`6 N previous definition is here` |
| `int f(void) { int f(int); return 0; }` | `19 E conflicting types for 'f'`<br>`5 N previous definition is here` |
| `void f(int g) { int g(void); }` | `21 E redefinition of 'g' as different kind of symbol`<br>`12 N previous definition is here` |
| `void f(int g(void)) { extern int g(void); }` | `34 E redefinition of 'g' as different kind of symbol`<br>`12 N previous definition is here` |
| `void f(void) { typedef int F(void); F g; g(); }` | — |
| `void f(void) { typedef int F(void); F g { } }` | `40 E expected ';' at end of declaration` |
| `void f(void) { inline int g(void); g(); } inline int g(void) { return 1; }` | — |
| `inline int g(void) { return 1; } void f(void) { extern int g(void); }` | — |
| `void f(void) { _Noreturn void g(void); g(); } void g(void);` | — |
| `void f(void) { int printf(const char *, ...); }` | — |
| `void f(void) { int printf(int); }` | `20 W incompatible redeclaration of library function 'printf' [-Wincompatible-library-redeclaration]`<br>`20 N 'printf' is a builtin with type 'int (const char *, ...)'` |
| `void f(void) { int malloc; malloc = 1; }` | — |
| `void f(void) { float strlen(void); }` | `22 W incompatible redeclaration of library function 'strlen' [-Wincompatible-library-redeclaration]`<br>`22 N 'strlen' is a builtin with type 'unsigned long (const char *)'` |
| `void f(void) { int strlen; }` | — |
| `void f(void) { double strlen; } int strlen(int);` | `37 W incompatible redeclaration of library function 'strlen' [-Wincompatible-library-redeclaration]`<br>`37 N 'strlen' is a builtin with type 'unsigned long (const char *)'` |

#### `3-scope`: scopes

The input is the whole file.

| input | Clang 18 |
|---|---|
| `void f(int a) { int a; }` | `21 E redefinition of 'a'`<br>`12 N previous definition is here` |
| `void f(int a) { { int a; } }` | — |
| `void f(int a) { extern int a; }` | `28 E extern declaration of 'a' follows non-extern declaration`<br>`12 N previous definition is here` |
| `void f(int a) { typedef int a; }` | `29 E redefinition of 'a' as different kind of symbol`<br>`12 N previous definition is here` |
| `void f(int a) { int b = a; float a; }` | `34 E redefinition of 'a' with a different type: 'float' vs 'int'`<br>`12 N previous definition is here` |
| `void f(int a) { for (int a = 0; ; ) ; }` | — |
| `void f(int a) { struct a { int x; } b; }` | — |
| `void f(int a) { enum { a }; }` | `24 E redefinition of 'a'`<br>`12 N previous definition is here` |
| `void f(int a) { a: goto a; }` | — |
| `void f(struct S { int x; } *a) { struct S b; }` | `15 W declaration of 'struct S' will not be visible outside of this function [-Wvisibility]` |
| `void f(struct S { int x; } *a) { struct S { int y; } b; }` | `15 W declaration of 'struct S' will not be visible outside of this function [-Wvisibility]`<br>`41 E redefinition of 'S'`<br>`15 N previous definition is here` |
| `void f(struct S { int x; } *a) { { struct S { int y; } b; } }` | `15 W declaration of 'struct S' will not be visible outside of this function [-Wvisibility]` |
| `void f(struct S *a) { struct S { int y; } b; a = &b; }` | `15 W declaration of 'struct S' will not be visible outside of this function [-Wvisibility]` |
| `void f(struct S *a) { a->x; }` | `15 W declaration of 'struct S' will not be visible outside of this function [-Wvisibility]`<br>`24 E incomplete definition of type 'struct S'`<br>`15 N forward declaration of 'struct S'` |
| `void f(enum E { A, B } a) { a = A; int A; }` | `13 W declaration of 'enum E' will not be visible outside of this function [-Wvisibility]`<br>`40 E redefinition of 'A' as different kind of symbol`<br>`17 N previous definition is here` |
| `int f(int a, int b[a]) { return a; int b; }` | `40 E redefinition of 'b' with a different type: 'int' vs 'int *'`<br>`18 N previous definition is here` |
| `typedef int T; void f(void) { int T; T = 1; }` | — |
| `typedef int T; void f(void) { T T; T = 1; }` | — |
| `typedef int T; void f(void) { T T = 1, x; T y; }` | `44 E expected ';' after expression`<br>`45 E use of undeclared identifier 'y'`<br>`43 W expression result unused [-Wunused-value]` |
| `typedef int T; void f(void) { int T; T x; }` | `39 E expected ';' after expression`<br>`40 E use of undeclared identifier 'x'`<br>`38 W expression result unused [-Wunused-value]` |
| `typedef int T; void f(void) { { int T; } T x; }` | — |
| `void f(void) { int T; typedef int T; }` | `35 E redefinition of 'T' as different kind of symbol`<br>`20 N previous definition is here` |
| `void f(void) { typedef int T; int T; }` | `35 E redefinition of 'T' as different kind of symbol`<br>`28 N previous definition is here` |
| `void f(void) { typedef int T; typedef int T; }` | — |
| `void f(void) { typedef int T; typedef float T; }` | `45 E typedef redefinition with different types ('float' vs 'int')`<br>`28 N previous definition is here` |
| `void f(void) { typedef int T; { typedef float T; T x; } T y; }` | — |
| `void f(void) { int T; { typedef int T; T x; } T = 1; }` | — |
| `typedef int T; void f(void) { for (int T = 0; T < 1; T++) T = 2; T x; }` | — |
| `typedef int T; void f(void) { T: ; T x; goto T; }` | — |
| `typedef int T; void f(int T) { T = 1; }` | — |
| `typedef int T; void f(T T) { T = 1; }` | — |
| `typedef int T; void f(void) { if (sizeof(enum { T })) T; T x; }` | `55 W expression result unused [-Wunused-value]` |
| `typedef int T; void f(void) { sizeof(enum { T }); T x; }` | `52 E expected ';' after expression`<br>`53 E use of undeclared identifier 'x'`<br>`31 W expression result unused [-Wunused-value]`<br>`51 W expression result unused [-Wunused-value]` |
| `typedef int T; void f(void) { T(x); x = 1; }` | — |
| `typedef int T; void f(void) { T(1); }` | `33 E expected identifier or '('`<br>`33 E expected ')'`<br>`32 N to match this '('` |
| `typedef int T; void f(void) { T * x; x = 0; }` | — |
| `typedef int T; void f(void) { (T)+1; }` | `31 W expression result unused [-Wunused-value]` |
| `typedef int T; void f(void) { T; }` | `31 X declaration does not declare anything [-Wmissing-declarations]` |
| `typedef int T; void f(void) { const T; }` | `31 X declaration does not declare anything [-Wmissing-declarations]` |
| `typedef int T; void f(void) { unsigned T; T = 1; }` | — |
| `typedef int T; void f(void) { const T = 1; }` | `39 E expected identifier or '('` |
| `typedef int T; void f(void) { int x = T; }` | `39 E unexpected type name 'T': expected expression` |
| `typedef int T; void f(void) { T = 1; }` | `33 E expected identifier or '('` |
| `typedef int T; void f(void) { T.a = 1; }` | `32 E expected identifier or '('` |
| `typedef int T; void f(void) { T ? 1 : 2; }` | `33 E expected identifier or '('` |
| `typedef struct T T; void f(void) { T *T; T->a; }` | `43 E incomplete definition of type 'struct T'`<br>`16 N forward declaration of 'struct T'` |
| `typedef int T; void f(void) { T x, T; T y; }` | `40 E expected ';' after expression`<br>`41 E use of undeclared identifier 'y'`<br>`39 W expression result unused [-Wunused-value]` |
| `typedef int T; void f(void) { static T, y; }` | `39 E expected identifier or '('` |

#### `3-storage`: storage classes and initializers

| input | Clang 18 |
|---|---|
| `int x;` | — |
| `int x = 1;` | — |
| `auto int x;` | — |
| `auto int x = 1;` | — |
| `register int x = 1;` | — |
| `static int x;` | — |
| `static int x = 1;` | — |
| `static int x = i;` | `16 E initializer element is not a compile-time constant` |
| `static int x = ci;` | — |
| `static int *x = &i;` | — |
| `int y; static int *x = &y;` | `24 E initializer element is not a compile-time constant` |
| `static int y; static int *x = &y;` | — |
| `static int y[3]; static int *x = y + 1;` | — |
| `extern int x;` | — |
| `extern int x = 1;` | `12 E declaration of block scope identifier with linkage cannot have an initializer` |
| `extern int x = i;` | `12 E declaration of block scope identifier with linkage cannot have an initializer` |
| `extern int x[];` | — |
| `static int x[];` | `12 E definition of variable with array type needs an explicit size or an initializer` |
| `int x[];` | `5 E definition of variable with array type needs an explicit size or an initializer` |
| `int x[] = { 1, 2 };` | — |
| `static int x[] = { 1, 2 };` | — |
| `extern int x[] = { 1, 2 };` | `12 E declaration of block scope identifier with linkage cannot have an initializer` |
| `_Thread_local int x;` | `1 E '_Thread_local' variables must have global storage` |
| `static _Thread_local int x;` | — |
| `extern _Thread_local int x;` | — |
| `_Thread_local static int x = 1;` | — |
| `static _Thread_local int x = i;` | `30 E initializer element is not a compile-time constant` |
| `auto _Thread_local int x;` | `6 E cannot combine with previous 'auto' declaration specifier` |
| `register _Thread_local int x;` | `10 E cannot combine with previous 'register' declaration specifier` |
| `typedef int x = 1;` | `13 E illegal initializer (only variables can be initialized)` |
| `static extern int x;` | `8 E cannot combine with previous 'static' declaration specifier` |
| `auto register int x;` | `6 E cannot combine with previous 'auto' declaration specifier` |
| `auto static int x;` | `6 E cannot combine with previous 'auto' declaration specifier` |
| `typedef static int x;` | `9 E cannot combine with previous 'typedef' declaration specifier` |
| `register int x; &x;` | `17 E address of register variable requested` |
| `register int x[3]; x[1] = 0;` | `20 E address of register variable requested` |
| `register int x[3]; p = x;` | `24 E address of register variable requested` |
| `register int x[3]; p = &x[0];` | `25 E address of register variable requested` |
| `register int x[3]; sizeof x;` | `20 W expression result unused [-Wunused-value]` |
| `register struct S t; t.a = 1;` | — |
| `register struct S t; &t.a;` | `22 E address of register variable requested` |
| `register struct { int a[3]; } t; t.a[1] = 1;` | — |
| `register int (*x)[3]; &*x;` | `23 W expression result unused [-Wunused-value]` |
| `register int x; int *y = &x;` | `26 E address of register variable requested` |
| `register int x; (void)&(x);` | `23 E address of register variable requested` |
| `register static int x;` | `10 E cannot combine with previous 'register' declaration specifier` |
| `inline int x;` | `1 E 'inline' can only appear on functions` |
| `inline int g(void);` | — |
| `_Noreturn int x;` | `1 E '_Noreturn' can only appear on functions` |
| `_Noreturn void g(void);` | — |
| `inline void g(void); g();` | `13 W inline function 'g' is not defined [-Wundefined-inline]`<br>`22 N used here` |
| `static inline int g(void);` | `1 E function declared in block scope cannot have 'static' storage class` |
| `auto int g(void);` | `1 E illegal storage class on function` |
| `register int g(void);` | `1 E illegal storage class on function` |
| `static int g(void);` | `1 E function declared in block scope cannot have 'static' storage class` |
| `static int g(void); g();` | `1 E function declared in block scope cannot have 'static' storage class` |
| `extern int g(void);` | — |
| `extern inline int g(void);` | — |
| `_Thread_local int g(void);` | `1 E '_Thread_local' is only allowed on variable declarations` |
| `int g(void) = 1;` | `5 E illegal initializer (only variables can be initialized)` |
| `int g(void);` | — |
| `int g();` | `6 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]` |
| `int g(a);` | `7 E a parameter list without types is only allowed in a function definition` |
| `int g(), x;` | `6 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]` |
| `_Alignas(16) int x;` | — |
| `_Alignas(1) int x;` | `1 E requested alignment is less than minimum alignment of 4 for type 'int'` |
| `register _Alignas(16) int x;` | `10 E '_Alignas' attribute cannot be applied to a variable with 'register' storage class` |
| `_Alignas(3) int x;` | `1 E requested alignment is not a power of 2` |
| `x;` | `1 E use of undeclared identifier 'x'` |
| `const x = 1;` | `7 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]` |
| `static x = 1;` | `8 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]` |
| `long;` | `1 X declaration does not declare anything [-Wmissing-declarations]` |
| `int int x;` | `5 E cannot combine with previous 'int' declaration specifier` |
| `void x;` | `6 E variable has incomplete type 'void'` |
| `struct I x;` | `10 E variable has incomplete type 'struct I'`<br>`prelude N forward declaration of 'struct I'` |
| `struct Nope x;` | `13 E variable has incomplete type 'struct Nope'`<br>`8 N forward declaration of 'struct Nope'` |
| `extern struct I x;` | — |
| `static struct I x;` | `17 E variable has incomplete type 'struct I'`<br>`prelude N forward declaration of 'struct I'` |
| `struct I x = { 1 };` | `10 E variable has incomplete type 'struct I'`<br>`prelude N forward declaration of 'struct I'` |
| `struct I *x;` | — |
| `struct I x[2];` | `11 E array has incomplete element type 'struct I'`<br>`prelude N forward declaration of 'struct I'` |
| `extern struct I x[2];` | `18 E array has incomplete element type 'struct I'`<br>`prelude N forward declaration of 'struct I'` |
| `extern void x;` | — |
| `extern struct Nope x;` | — |
| `enum Nope x;` | `6 P ISO C forbids forward references to 'enum' types [-Wpedantic]`<br>`11 E variable has incomplete type 'enum Nope'`<br>`6 N forward declaration of 'enum Nope'` |
| `extern enum Nope x;` | `13 P ISO C forbids forward references to 'enum' types [-Wpedantic]` |
| `int x(void)[3];` | `6 E function cannot return array type 'int[3]'` |
| `int x[2](void);` | `6 E 'x' declared as array of functions of type 'int (void)'` |
| `const int x;` | — |
| `volatile int x = 1, *y = &x;` | — |
| `_Atomic int x = 1; x++;` | — |
| `_Atomic struct S x; x.a;` | `22 D accessing a member of an atomic structure or union is undefined behavior [-Watomic-access]`<br>`23 W expression result unused [-Wunused-value]` |
| `int x, x;` | `8 E redefinition of 'x'`<br>`5 N previous definition is here` |
| `int x = x + 1;` | — |
| `int x : 3;` | `7 E expected ';' at end of declaration`<br>`9 W expression result unused [-Wunused-value]` |
| `__thread int x;` | `1 E '__thread' variables must have global storage` |
| `static __thread int x;` | — |
| `__auto_type x = 1;` | `1 P '__auto_type' is a GNU extension [-Wgnu-auto-type]` |
| `int x asm("eax");` | `6 E expected ';' at end of declaration`<br>gnu17: `7 P extension used [-Wlanguage-extension-token]`<br>`11 W ignored asm label 'eax' on automatic variable` |
| `register int x asm("eax");` | `15 E expected ';' at end of declaration`<br>gnu17: `16 P extension used [-Wlanguage-extension-token]` |
| `extern int x asm("y");` | `13 E expected ';' at end of declaration`<br>gnu17: `14 P extension used [-Wlanguage-extension-token]` |
| `static int x asm("y");` | `13 E expected ';' at end of declaration`<br>gnu17: `14 P extension used [-Wlanguage-extension-token]` |
| `int x __attribute__((aligned(16)));` | — |
| `int x __attribute__((cleanup(f1)));` | `30 E 'cleanup' function 'f1' parameter has type 'int' which is incompatible with type 'int *'` |
| `int x __attribute__((section("a")));` | `22 E 'section' attribute only applies to functions, global variables, Objective-C methods, and Objective-C properties` |
| `static int x __attribute__((section("a")));` | —<br>macOS: `37 E argument to 'section' attribute is not valid for this target: mach-o section specifier requires a segment and section separated by a comma` |
| `int x __attribute__((weak));` | `22 E weak declaration cannot have internal linkage` |
| `extern int x __attribute__((weak));` | — |
| `int x __attribute__((alias("i")));` | `22 E 'alias' attribute only applies to functions and global variables` |
| `int x __attribute__((common));` | — |
| `int x __attribute__((noreturn));` | `22 W 'noreturn' only applies to function types; type here is 'int' [-Wignored-attributes]` |
| `int x __attribute__((unused));` | — |
| `struct S x = { 1, 2, 3 };` | `22 X excess elements in struct initializer [-Wexcess-initializers]` |
| `struct S x = s;` | — |
| `struct S x = { s };` | `16 E initializing 'int' with an expression of incompatible type 'struct S'` |
| `struct S x = { fs() };` | `16 E initializing 'int' with an expression of incompatible type 'struct S'` |
| `int x[3] = arr;` | `5 E array initializer must be an initializer list or wide string literal` |
| `int x[2] = { i, j };` | — |
| `static int x[2] = { i };` | `21 E initializer element is not a compile-time constant` |
| `int x = { 1 };` | — |
| `int x = { };` | `9 P use of an empty initializer is a C23 extension [-Wc23-extensions]` |
| `int x = { 1, 2 };` | `14 X excess elements in scalar initializer [-Wexcess-initializers]` |
| `int x = fv();` | `5 E initializing 'int' with an expression of incompatible type 'void'` |
| `char x[2] = "abc";` | `13 X initializer-string for char array is too long [-Wexcess-initializers]` |
| `char x[] = "abc";` | — |
| `char x[3] = "abc";` | — |
| `char *x = "abc";` | — |
| `char x[] = { "abc" };` | — |
| `struct { int a; int b[]; } x = { 1, { 2 } };` | `37 E initialization of flexible array member is not allowed`<br>`21 N initialized flexible array member 'b' is here` |
| `static struct { int a; int b[]; } x = { 1, { 2 } };` | `44 P flexible array initialization is a GNU extension [-Wgnu-flexible-array-initializer]`<br>`28 PN initialized flexible array member 'b' is here` |
| `int x = 1, y = x;` | — |
| `int x[sizeof x];` | `14 E use of undeclared identifier 'x'` |
| `int f;` | — |
| `int f0 = f0();` | `12 E called object type 'int' is not a function or function pointer` |
| `static int x = sizeof x;` | — |
| `static const int y = 1; static int x = y;` | — |
| `const int y = 1; static int x = y;` | — |
| `static char x[] = __func__;` | `13 E array initializer must be an initializer list or string literal` |
| `static double x = 1.0 / 3;` | — |
| `static double x = 1 / 0;` | `19 E initializer element is not a compile-time constant`<br>`21 W division by zero is undefined [-Wdivision-by-zero]` |
| `static int x = (int){1};` | — |
| `static int *x = &(int){1};` | `17 E initializer element is not a compile-time constant` |
| `static int *x = (int[]){1};` | `17 E initializer element is not a compile-time constant` |
| `static int x = f0();` | `16 E initializer element is not a compile-time constant` |
| `static int x = ({ 1; });` | `17 P use of GNU statement expression extension [-Wgnu-statement-expression]` |
| `static void *x = &x;` | — |

#### `3-tags`: tags, enumerators, `_Static_assert`

| input | Clang 18 |
|---|---|
| `struct Q { int a; } x; struct Q;` | — |
| `struct Q { int a; } x; { struct Q; struct Q *y; y->a; }` | `50 E incomplete definition of type 'struct Q'`<br>`33 N forward declaration of 'struct Q'` |
| `struct Q { int a; } x; { struct Q { int b; } y; y.b = 1; y.a; }` | `60 E no member named 'a' in 'struct Q'` |
| `struct Q { int a; } x; struct Q { int b; };` | `31 E redefinition of 'Q'`<br>`8 N previous definition is here` |
| `{ struct Q *y; struct Q { int b; }; y->b; }` | `40 W expression result unused [-Wunused-value]` |
| `struct Q *y; { struct Q { int b; }; y->b; }` | `38 E incomplete definition of type 'struct Q'`<br>`8 N forward declaration of 'struct Q'` |
| `struct S y; y.a = 1; { struct S { int z; } y; y.z = 1; }` | — |
| `struct I { int z; }; struct I y; pi = &y;` | `37 X incompatible pointer types assigning to 'struct I *' from 'struct I *' [-Wincompatible-pointer-types]` |
| `{ struct I; struct I { int z; }; } pi->z;` | `38 E incomplete definition of type 'struct I'`<br>`prelude N forward declaration of 'struct I'` |
| `struct Q; { struct Q { int a; } x; } struct Q y;` | `47 E variable has incomplete type 'struct Q'`<br>`8 N forward declaration of 'struct Q'` |
| `enum Q { Q1 } x = Q1; { enum Q { Q2 } y = Q2; }` | — |
| `enum { Q1, Q1 };` | `12 E redefinition of enumerator 'Q1'`<br>`8 N previous definition is here` |
| `enum { EA };` | — |
| `enum { Q1 }; int Q1;` | `18 E redefinition of 'Q1' as different kind of symbol`<br>`8 N previous definition is here` |
| `int Q1; enum { Q1 };` | `16 E redefinition of 'Q1'`<br>`5 N previous definition is here` |
| `enum { Q1 = sizeof(int) } x; char y[Q1];` | — |
| `enum { Q1 = 1 / 0 };` | `13 E expression is not an integer constant expression`<br>`15 N division by zero` |
| `enum { Q1 = i };` | `13 E expression is not an integer constant expression` |
| `enum { i2 = 3, j2 = i2 + 1 };` | — |
| `enum { i = 3 }; int x[i];` | — |
| `int i; { enum { i = 3 }; switch (3) { case i: ; } }` | — |
| `union S x;` | `1 E use of 'S' with tag type that does not match previous declaration`<br>`prelude N previous use is here` |
| `enum S x;` | `1 E use of 'S' with tag type that does not match previous declaration`<br>`prelude N previous use is here` |
| `struct E x;` | `1 E use of 'E' with tag type that does not match previous declaration`<br>`prelude N previous use is here` |
| `{ union S; union S x; }` | `20 E variable has incomplete type 'union S'`<br>`9 N forward declaration of 'union S'` |
| `struct { int a; } x, y; x = y;` | — |
| `struct { int a; } x; struct { int a; } y; x = y;` | `45 E assigning to 'struct (unnamed struct at t.c:3:1)' from incompatible type 'struct (unnamed struct at t.c:3:22)'` |
| `struct Q { int a; struct Q b; };` | `28 E field has incomplete type 'struct Q'`<br>`8 N definition of 'struct Q' is not complete until the closing '}'` |
| `struct Q { int a[i]; };` | `16 E fields must have a constant size: 'variable length array in structure' extension will never be supported` |
| `struct Q { int (*a)[i]; };` | `18 E fields must have a constant size: 'variable length array in structure' extension will never be supported` |
| `struct Q { int a[ci]; };` | `16 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `struct Q { int a : i; };` | `20 E expression is not an integer constant expression` |
| `struct Q { int f(void); };` | `16 E field 'f' declared as a function` |
| `struct Q { extern int a; };` | `12 E type name does not allow storage class to be specified` |
| `struct Q { int a; } const;` | `21 W 'const' ignored on this declaration [-Wmissing-declarations]` |
| `static struct Q { int a; };` | `1 W 'static' ignored on this declaration [-Wmissing-declarations]` |
| `struct Q { };` | `1 P empty struct is a GNU extension [-Wgnu-empty-struct]` |
| `struct { int a; };` | `1 X declaration does not declare anything [-Wmissing-declarations]` |
| `struct Q { int a; int a; };` | `23 E duplicate member 'a'`<br>`16 N previous declaration is here` |
| `extern struct Q { int a; } x;` | — |
| `typedef struct Q { int a; };` | `1 X typedef requires a name [-Wmissing-declarations]` |
| `typedef struct { int a; } T; T x = { 1 };` | — |
| `sizeof(struct Q { int a; }); struct Q x;` | `1 W expression result unused [-Wunused-value]` |
| `(void)(struct Q { int a; } *)0; struct Q x;` | — |
| `if (sizeof(struct Q { int a; })) ; struct Q x;` | `34 W if statement has empty body [-Wempty-body]`<br>`34 N put the semicolon on a separate line to silence this warning`<br>`45 E variable has incomplete type 'struct Q'`<br>`43 N forward declaration of 'struct Q'` |
| `for (struct Q { int a; } x; ; ) ; struct Q y;` | `44 E variable has incomplete type 'struct Q'`<br>`42 N forward declaration of 'struct Q'`<br>`33 W for loop has empty body [-Wempty-body]`<br>`33 N put the semicolon on a separate line to silence this warning` |
| `while (sizeof(struct Q { int a; })) ; struct Q y;` | `48 E variable has incomplete type 'struct Q'`<br>`46 N forward declaration of 'struct Q'`<br>`37 W while loop has empty body [-Wempty-body]`<br>`37 N put the semicolon on a separate line to silence this warning` |
| `if (i) sizeof(struct Q { int a; }); struct Q y;` | `46 E variable has incomplete type 'struct Q'`<br>`44 N forward declaration of 'struct Q'`<br>`8 W expression result unused [-Wunused-value]` |
| `i = ((struct Q { int a; }){ 1 }).a; struct Q x;` | — |
| `struct Q { int a; } x = { 1 }, *y = &x;` | — |
| `_Static_assert(1, "a");` | — |
| `_Static_assert(0, "a");` | `16 E static assertion failed: a` |
| `_Static_assert(0);` | `17 X '_Static_assert' with no message is a C23 extension [-Wc23-extensions]`<br>`16 E static assertion failed` |
| `_Static_assert(sizeof(int) == 4);` | `32 X '_Static_assert' with no message is a C23 extension [-Wc23-extensions]` |
| `_Static_assert(i, "a");` | `16 E static assertion expression is not an integral constant expression` |
| `_Static_assert(ci, "a");` | `16 P expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]` |
| `const int x = 1; _Static_assert(x, "a");` | `33 P expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]` |
| `_Static_assert(1 == 2, "a");` | `16 E static assertion failed due to requirement '1 == 2': a` |
| `_Static_assert(1.0, "a");` | `16 P expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]` |
| `;` | — |
| `;;;` | — |
| `int x;;` | — |
| `struct S;` | — |
| `enum E;` | `6 P ISO C forbids forward references to 'enum' types [-Wpedantic]` |
| `enum Nope2;` | `6 P ISO C forbids forward references to 'enum' types [-Wpedantic]` |
| `struct Q { int a; } x; struct Q *y = &x; { typedef struct Q R; R *z = y; }` | — |
| `int x = sizeof(struct S { char c; }), y = sizeof(struct S);` | — |

#### `3-tu-end`: the end of the translation unit

The input is the whole file.

| input | Clang 18 |
|---|---|
| `static int g(void); void f(void) { g(); }` | `12 W function 'g' has internal linkage but is not defined [-Wundefined-internal]`<br>`36 N used here` |
| `static int g(void); void f(void) { (void)sizeof g(); }` | — |
| `static int g(void); void f(void) { if (0) g(); }` | `12 W function 'g' has internal linkage but is not defined [-Wundefined-internal]`<br>`43 N used here` |
| `static int g(void); int (*p)(void) = g;` | `12 W function 'g' has internal linkage but is not defined [-Wundefined-internal]`<br>`38 N used here` |
| `static int g(void); void f(void) { g(); } static int g(void) { return 1; }` | — |
| `inline int g(void); void f(void) { g(); }` | `12 W inline function 'g' is not defined [-Wundefined-inline]`<br>`36 N used here` |
| `inline int g(void); void f(void) { g(); g(); }` | `12 W inline function 'g' is not defined [-Wundefined-inline]`<br>`36 N used here` |
| `inline int g(void); extern int g(void); void f(void) { g(); }` | `12 W inline function 'g' is not defined [-Wundefined-inline]`<br>`56 N used here` |
| `extern inline int g(void); void f(void) { g(); }` | `19 W inline function 'g' is not defined [-Wundefined-inline]`<br>`43 N used here` |
| `static inline int g(void); void f(void) { g(); }` | `19 W function 'g' has internal linkage but is not defined [-Wundefined-internal]`<br>`43 N used here` |
| `static int g(void); static int h(void); void f(void) { h(); g(); }` | `32 W function 'h' has internal linkage but is not defined [-Wundefined-internal]`<br>`56 N used here`<br>`12 W function 'g' has internal linkage but is not defined [-Wundefined-internal]`<br>`61 N used here` |
| `static int x[]; void f(void) { x[0] = 1; }` | `12 W tentative array definition assumed to have one element` |
| `static int g(void); void f(void) { nope; g(); }` | `36 E use of undeclared identifier 'nope'` |
| `static int g(void); void f(void) { _Generic(g(), int: 1); }` | `55 W expression result unused [-Wunused-value]` |
| `static int g(void); void f(void) { extern int g(void); g(); }` | `12 W function 'g' has internal linkage but is not defined [-Wundefined-internal]`<br>`56 N used here` |
| `__attribute__((unused)) static int g(void); void f(void) { g(); }` | `36 W function 'g' has internal linkage but is not defined [-Wundefined-internal]`<br>`60 N used here` |
| `static int g(void) __attribute__((weakref("h"))); void f(void) { g(); }` | — |
| `static int g(void) { return 1; }` | — |
| `static int g(void) { return g(); }` | — |
| `static int x;` | — |
| `inline int g(void) { return h2(); } ` | `29 D call to undeclared function 'h2'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]` |

### B.4 Variable length arrays

#### `4-bounds`: bounds

Wrapper:

```c
void f(int n, int m) { const int cn = 3; const int cr = n; static const int sn = 4; enum { K = 3
};
```

| input | Clang 18 |
|---|---|
| `int x[n];` | — |
| `int x[cn];` | — |
| `int x[sn];` | — |
| `int x[K];` | — |
| `int x[ci];` | — |
| `int x[cr];` | — |
| `static int x[n];` | `12 E variable length array declaration cannot have 'static' storage duration` |
| `static int x[cn];` | `12 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `static int x[sn];` | `12 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `static int x[ci];` | `12 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `static int x[cr];` | `12 E variable length array declaration cannot have 'static' storage duration` |
| `extern int x[n];` | `12 E variable length array declaration cannot have 'extern' linkage` |
| `extern int x[cn];` | `12 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `extern int x[ci];` | `12 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `register int x[n];` | — |
| `register int x[cn];` | — |
| `_Thread_local static int x[n];` | `26 E variable length array declaration cannot have 'static' storage duration` |
| `_Thread_local static int x[cn];` | `26 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `int x[n] = { 1 };` | `7 E variable-sized object may not be initialized` |
| `int x[n] = { };` | `12 P use of an empty initializer is a C23 extension [-Wc23-extensions]` |
| `int x[n] = "a";` | `5 E variable-sized object may not be initialized` |
| `char x[n] = "a";` | `6 E variable-sized object may not be initialized` |
| `int x[cn] = { 1 };` | `5 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `int x[cn] = { 1, 2, 3, 4 };` | `5 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]`<br>`24 X excess elements in array initializer [-Wexcess-initializers]` |
| `int x[cn] = { };` | `5 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]`<br>`13 P use of an empty initializer is a C23 extension [-Wc23-extensions]` |
| `char x[cn] = "a";` | `6 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `char x[cn] = "abcdef";` | `6 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]`<br>`14 X initializer-string for char array is too long [-Wexcess-initializers]` |
| `static int x[cn] = { 1 };` | `12 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `static int x[n] = { 1 };` | `12 E variable length array declaration cannot have 'static' storage duration` |
| `extern int x[cn] = { 1 };` | `12 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]`<br>`12 E declaration of block scope identifier with linkage cannot have an initializer` |
| `struct { int x[n]; } y;` | `14 E fields must have a constant size: 'variable length array in structure' extension will never be supported` |
| `struct { int x[cn]; } y;` | `14 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `struct { int x[ci]; } y;` | `14 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `struct { int (*x)[n]; } y;` | `16 E fields must have a constant size: 'variable length array in structure' extension will never be supported` |
| `struct { int (*x)[cn]; } y;` | `16 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `union { int x[cn]; } y;` | `13 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `typedef int T[n]; T x;` | — |
| `typedef int T[cn]; T x;` | — |
| `typedef int T[n]; static T x;` | `28 E variable length array declaration cannot have 'static' storage duration` |
| `typedef int T[cn]; static T x;` | `29 E variable length array declaration cannot have 'static' storage duration` |
| `typedef int T[cn]; extern T x;` | `29 E variable length array declaration cannot have 'extern' linkage` |
| `typedef int T[cn]; T x = { 1 };` | `15 E variable-sized object may not be initialized` |
| `typedef int T[cn]; struct { T x; } y;` | `31 E fields must have a constant size: 'variable length array in structure' extension will never be supported` |
| `typedef int T[n]; static T *x;` | — |
| `typedef int T[cn]; static T *x;` | — |
| `typedef int T[cn]; extern T *x;` | `30 E variably modified type declaration cannot have 'extern' linkage` |
| `static int (*x)[n];` | — |
| `static int (*x)[cn];` | — |
| `static int (*x)[n] = 0;` | — |
| `extern int (*x)[n];` | `14 E variably modified type declaration cannot have 'extern' linkage` |
| `extern int (*x)[cn];` | `14 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `int (*x)[n];` | — |
| `int (*x)[cn] = 0;` | — |
| `static int (*x[2])[n];` | — |
| `static int *x[n];` | `13 E variable length array declaration cannot have 'static' storage duration` |
| `int x[n][m];` | — |
| `int x[2][n];` | — |
| `int x[n][2];` | — |
| `int x[n][cn];` | — |
| `static int x[cn][n];` | `12 E variable length array declaration cannot have 'static' storage duration` |
| `static int x[n][cn];` | `12 E variable length array declaration cannot have 'static' storage duration` |
| `static int x[cn][cn];` | `12 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `static int x[2][cn];` | `12 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `int x[cn][2] = { { 1 } };` | `5 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `int x[n][];` | `6 E array has incomplete element type 'int[]'` |
| `int x[];` | `5 E definition of variable with array type needs an explicit size or an initializer` |
| `int x[][n];` | `5 E definition of variable with array type needs an explicit size or an initializer` |
| `int x[][n] = { { 1 } };` | `9 E variable-sized object may not be initialized` |
| `int x[][cn] = { { 1 } };` | `9 E variable-sized object may not be initialized` |
| `int x[][cn] = { { 1 }, { 2 } };` | `9 E variable-sized object may not be initialized`<br>`9 E variable-sized object may not be initialized` |
| `int x[-1];` | `7 E 'x' declared as an array with a negative size` |
| `int x[-cn];` | — |
| `int x[0];` | `7 P zero size arrays are an extension [-Wzero-length-array]` |
| `int x[cn - 3];` | — |
| `int x[-n];` | — |
| `static int x[-cn];` | `12 E variable length array declaration cannot have 'static' storage duration` |
| `static int x[cn - 3];` | `12 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `static int x[-1];` | `14 E 'x' declared as an array with a negative size` |
| `int x[cn - 5];` | — |
| `int x[1.5];` | `7 E size of array has non-integer type 'double'` |
| `int x[d];` | `7 E size of array has non-integer type 'double'` |
| `int x[p];` | `7 E size of array has non-integer type 'int *'` |
| `int x[s];` | `7 E size of array has non-integer type 'struct S'` |
| `int x["a"];` | `7 E size of array has non-integer type 'char[2]'` |
| `int x[(int)1.5];` | — |
| `int x[(int)cn];` | — |
| `int x[cn + 1];` | — |
| `int x[cn * 2 + K];` | — |
| `int x[n + 1];` | — |
| `int x[1 / 0];` | — |
| `int x[n / 0];` | — |
| `int x[cn / 0];` | — |
| `static int x[1 / 0];` | `12 E variable length array declaration cannot have 'static' storage duration` |
| `int x[f0()];` | — |
| `static int x[f0()];` | `12 E variable length array declaration cannot have 'static' storage duration` |
| `int x[n++];` | — |
| `int x[(n, 3)];` | `8 W left operand of comma operator has no effect [-Wunused-value]` |
| `static int x[(n, 3)];` | `12 E variable length array declaration cannot have 'static' storage duration`<br>`15 W left operand of comma operator has no effect [-Wunused-value]` |
| `int x[(1, 3)];` | `8 W left operand of comma operator has no effect [-Wunused-value]` |
| `int x[n ? 3 : 4];` | — |
| `int x[1 ? 3 : n];` | — |
| `int x[0 && n];` | — |
| `static int x[1 ? 3 : n];` | `12 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `int x[sizeof(n)];` | — |
| `int x[__builtin_constant_p(n)];` | `7 P zero size arrays are an extension [-Wzero-length-array]` |
| `int x[__builtin_strlen("abc")];` | — |
| `int x[__builtin_choose_expr(1, 3, n)];` | — |
| `int x[&arr[2] - arr];` | — |
| `int x[(long)&i];` | — |
| `int x[1000000000000];` | — |
| `int x[4611686018427387904];` | `7 E array is too large (4611686018427387904 elements)` |
| `int x[n][4611686018427387904];` | `10 E array is too large (4611686018427387904 elements)` |
| `int x[0x7fffffffffffffff];` | `7 E array is too large (9223372036854775807 elements)` |
| `int x[l];` | — |
| `int x[c];` | — |
| `int x[b];` | — |
| `int x[e];` | — |
| `int x[ai];` | — |
| `int x[n], y[n];` | — |
| `int x[n]; int y[sizeof x];` | — |
| `int x[n]; static int y[sizeof x];` | `22 E variable length array declaration cannot have 'static' storage duration` |
| `int x[cn]; static int y[sizeof x];` | `23 E variable length array declaration cannot have 'static' storage duration` |
| `int x[cn]; _Static_assert(sizeof x == 12, "");` | `27 E static assertion expression is not an integral constant expression` |
| `int x[K]; _Static_assert(sizeof x == 12, "");` | — |
| `int x[n]; _Static_assert(sizeof x, "");` | `26 E static assertion expression is not an integral constant expression` |
| `int x[*];` | `6 E star modifier used outside of function prototype`<br>`5 E definition of variable with array type needs an explicit size or an initializer` |
| `int x[static 3];` | `6 E 'static' used in array declarator outside of function prototype` |
| `int x[const 3];` | `6 E type qualifier used in array declarator outside of function prototype` |
| `int g(int x[n]);` | — |
| `int g(int x[*]);` | — |
| `int g(int x[cn]);` | — |
| `extern int g(int (*x)[n]);` | — |
| `int g(void)[n];` | `6 E function cannot return array type 'int[n]'` |
| `int (*g(void))[n];` | `7 E function declaration cannot have variably modified type` |
| `int (*g(void))[cn];` | `7 E function declaration cannot have variably modified type` |
| `int (*(*x)(void))[n];` | — |
| `void x[n];` | `7 E array has incomplete element type 'void'` |
| `struct I x[n];` | `11 E array has incomplete element type 'struct I'`<br>`prelude N forward declaration of 'struct I'` |
| `int x[n](void);` | `6 E 'x' declared as array of functions of type 'int (void)'` |
| `int (*x[n])(void);` | — |
| `const int x[n];` | — |
| `_Atomic int x[n];` | — |
| `int x[n] __attribute__((aligned(16)));` | — |
| `_Alignas(16) int x[n];` | — |
| `for (int x[n]; ; ) ;` | — |
| `for (static int x[cn]; ; ) ;` | `17 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]`<br>`17 E declaration of non-local variable in 'for' loop` |
| `int x[({ 3; })];` | `8 P use of GNU statement expression extension [-Wgnu-statement-expression]` |
| `int x[nope];` | `7 E use of undeclared identifier 'nope'` |
| `int x[1 = 2];` | `9 E expression is not assignable` |
| `int x[n] = { 1 }, y = nope;` | `7 E variable-sized object may not be initialized`<br>`23 E use of undeclared identifier 'nope'` |
| `volatile int vn = 3; int x[vn];` | — |
| `static int x[(int)sizeof(int[n])];` | `12 E variable length array declaration cannot have 'static' storage duration` |
| `int x[cn] = { [cn] = 1 };` | `5 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]`<br>`16 P expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]`<br>`16 E array designator index (3) exceeds array bounds (3)` |
| `int x[(int)cn == 3 ? 5 : n];` | — |

#### `4-bounds2`: bounds, more

Wrapper:

```c
void f(int n, int m) { const int cn = 3; const int cr = n; static const int sn = 4; enum { K = 3
};
```

| input | Clang 18 |
|---|---|
| `int x[1 ? 3 : n]; _Static_assert(sizeof x == 12, "");` | `34 E static assertion expression is not an integral constant expression` |
| `int x[0 && n]; _Static_assert(sizeof x == 0, "");` | `31 E static assertion expression is not an integral constant expression` |
| `int x[__builtin_strlen("abc")]; _Static_assert(sizeof x == 12, "");` | — |
| `int x[(int)1.5]; _Static_assert(sizeof x == 4, "");` | — |
| `int x[cn + 1]; _Static_assert(sizeof x == 16, "");` | `31 E static assertion expression is not an integral constant expression` |
| `int x[sizeof(n)]; _Static_assert(sizeof x == 16, "");` | — |
| `int x[ci]; _Static_assert(sizeof x == 4, "");` | `27 E static assertion expression is not an integral constant expression` |
| `int x[sn]; _Static_assert(sizeof x == 16, "");` | `27 E static assertion expression is not an integral constant expression` |
| `int x[n << 40];` | — |
| `int x[cn]; goto L; L: ;` | — |
| `static int x[0 && n];` | `12 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `static int x[__builtin_strlen("abc")];` | — |

#### `4-params`: parameters

The input is the whole file.

| input | Clang 18 |
|---|---|
| `void f(int n, int a[n]) { sizeof a; a++; }` | `34 W sizeof on array function parameter will return size of 'int *' instead of 'int[n]' [-Wsizeof-array-argument]`<br>`19 N declared here`<br>`27 W expression result unused [-Wunused-value]` |
| `void f(int n, int a[n][n]) { sizeof *a; }` | `30 W expression result unused [-Wunused-value]` |
| `void f(int n, int a[][n]) { sizeof *a; }` | `29 W expression result unused [-Wunused-value]` |
| `void f(int a[n], int n) { }` | `14 E use of undeclared identifier 'n'` |
| `int n; void f(int a[n], int n) { }` | — |
| `void f(int n, int a[*]) { }` | `19 E variable length array must be bound in function definition` |
| `void f(int n, int a[*]);` | — |
| `void f(int n, int a[][*]) { }` | `19 E variable length array must be bound in function definition` |
| `void f(int n, int a[][*]);` | — |
| `void f(int n, int (*a)[*]) { }` | `21 E variable length array must be bound in function definition` |
| `void f(int a[static 3]) { }` | — |
| `void f(int n, int a[static n]) { }` | — |
| `void f(int a[static]) { }` | `14 E 'static' may not be used without an array size` |
| `void f(int a[const]) { a++; }` | `25 E cannot assign to variable 'a' with const-qualified type 'int *const'`<br>`12 N variable 'a' declared const here` |
| `void f(int a[const 3]) { a = 0; }` | `28 E cannot assign to variable 'a' with const-qualified type 'int *const'`<br>`12 N variable 'a' declared const here` |
| `void f(int a[static const 3]) { }` | — |
| `void f(int a[][static 3]) { }` | `15 E 'static' used in non-outermost array type derivation` |
| `void f(int (*a)[static 3]) { }` | `16 E 'static' used in non-outermost array type derivation` |
| `void f(int a[static 0]) { }` | `21 P zero size arrays are an extension [-Wzero-length-array]` |
| `void f(int a[static -1]) { }` | `21 E 'a' declared as an array with a negative size` |
| `void f(int a[-1]) { }` | `14 E 'a' declared as an array with a negative size` |
| `void f(int a[0]) { }` | `14 P zero size arrays are an extension [-Wzero-length-array]` |
| `void f(int a[static *]) { }` | `14 E 'static' may not be used with an unspecified variable length array size`<br>`12 E variable length array must be bound in function definition` |
| `void f(int a[*]) { a[0]; }` | `12 E variable length array must be bound in function definition`<br>`23 W expression result unused [-Wunused-value]` |
| `void f(int n, int a[n++]) { }` | — |
| `void f(int n, int a[n]); void g(void) { int x[2]; f(3, x); }` | — |
| `void f(int a[static 3]); void g(void) { int x[2]; f(x); f(0); }` | `51 W array argument is too small; contains 2 elements, callee requires at least 3 [-Warray-bounds]`<br>`12 N callee declares array parameter as static here`<br>`57 W null passed to a callee that requires a non-null argument [-Wnonnull]`<br>`12 N callee declares array parameter as static here` |
| `void f(int n, int a[static n]); void g(void) { int x[2]; f(3, x); }` | — |
| `void f(int n, int a[n][n]); void f(int n, int a[*][*]);` | — |
| `void f(int n, int a[n][n]); void f(int n, int a[][3]) { }` | — |
| `void f(int n, int a[][3]); void f(int n, int a[][4]) { }` | `33 E conflicting types for 'f'`<br>`6 N previous declaration is here` |
| `void f(int n, int a[][n]); void g(int m) { int x[m][m]; f(m, x); int y[2][2]; f(2, y); }` | — |
| `int (*f(int n))[n] { return 0; }` | `17 E use of undeclared identifier 'n'` |
| `int n; int (*f(void))[n] { return 0; }` | `14 E function declaration cannot have variably modified type` |
| `int (*f(int n))[*] { return 0; }` | `16 E star modifier used outside of function prototype` |
| `int (*f(int n))[*];` | `16 E star modifier used outside of function prototype` |
| `void f(int n) { extern int (*g(int m))[m]; }` | `40 E use of undeclared identifier 'm'` |
| `int f(int n, int (*a)[n]) { int (*b)[n] = a; return sizeof *b; }` | — |
| `void f(int n, int a[({ n; })]) { }` | `22 P use of GNU statement expression extension [-Wgnu-statement-expression]`<br>`21 E statement expression not allowed at file scope` |
| `void f(a, n) int n; int a[n]; { }` | `6 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `void f(n, a) int n; int a[n]; { }` | `6 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `void f(a, n) int a[n]; int n; { }` | `20 E use of undeclared identifier 'n'`<br>`6 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `void f(a) int a[*]; { }` | `16 E star modifier used outside of function prototype`<br>`6 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `void f(a) int a[static 3]; { }` | `6 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `const int cn = 3; void f(int a[cn]) { }` | — |
| `const int cn = 3; void f(int a[][cn]) { }` | — |
| `void f(int n) { int a[n = 5]; }` | — |
| `void f(struct S { int a[3]; } s, int b[sizeof s]) { }` | `15 W declaration of 'struct S' will not be visible outside of this function [-Wvisibility]` |
| `void f(int n, int a[n], int b[sizeof *a]) { }` | — |
| `typedef int T[*];` | `14 E star modifier used outside of function prototype` |
| `void f(void) { typedef int T[*]; }` | `29 E star modifier used outside of function prototype` |
| `void f(int a[n]) { }` | `14 E use of undeclared identifier 'n'` |
| `void f(int f, int a[f]) { }` | — |
| `void f(int n, int a[1.5]) { }` | `21 E size of array has non-integer type 'double'` |
| `void f(int n, void a[n]) { }` | `21 E array has incomplete element type 'void'` |
| `void f(int n, struct I a[n]) { }` | `22 W declaration of 'struct I' will not be visible outside of this function [-Wvisibility]`<br>`25 E array has incomplete element type 'struct I'`<br>`22 N forward declaration of 'struct I'` |
| `void f(int n, int a[n]) { static int x[n]; }` | `38 E variable length array declaration cannot have 'static' storage duration` |

#### `4-uses`: uses

Wrapper: `void f(int n, int m) { int v[n]; const int cn = 3;` … `}`.

| input | Clang 18 |
|---|---|
| `i = sizeof v;` | — |
| `sizeof v;` | `1 W expression result unused [-Wunused-value]` |
| `sizeof(int[n]);` | `1 W expression result unused [-Wunused-value]` |
| `sizeof(int[n++]);` | `1 W expression result unused [-Wunused-value]` |
| `sizeof(int (*)[n++]);` | `1 W expression result unused [-Wunused-value]` |
| `sizeof(int[cn]);` | `1 W expression result unused [-Wunused-value]` |
| `sizeof(int[n][m]);` | `1 W expression result unused [-Wunused-value]` |
| `sizeof v[n++];` | `8 W expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]`<br>`1 W expression result unused [-Wunused-value]` |
| `sizeof(v[0]);` | `1 W expression result unused [-Wunused-value]` |
| `static int x = sizeof v;` | `16 E initializer element is not a compile-time constant` |
| `static int x = sizeof(int[cn]);` | `16 E initializer element is not a compile-time constant` |
| `static int x = sizeof(int[n]);` | `16 E initializer element is not a compile-time constant` |
| `_Static_assert(sizeof(int[cn]) == 12, "");` | `16 E static assertion expression is not an integral constant expression` |
| `enum { Z = sizeof v };` | `12 E expression is not an integer constant expression` |
| `enum { Z = sizeof(int[cn]) };` | `12 E expression is not an integer constant expression` |
| `switch (i) { case sizeof v: ; }` | `19 E expression is not an integer constant expression` |
| `int x[sizeof(int[n])];` | — |
| `_Alignof(int[n]);` | `1 W expression result unused [-Wunused-value]` |
| `_Alignof(v);` | `1 X '_Alignof' applied to an expression is a GNU extension [-Wgnu-alignof-expression]`<br>`1 W expression result unused [-Wunused-value]` |
| `_Alignas(int[n]) int x;` | — |
| `__builtin_offsetof(int[n], [1]);` | `28 E expected identifier` |
| `struct { int a : sizeof v; } x;` | `18 E expression is not an integer constant expression` |
| `(int (*)[n])p;` | `1 W expression result unused [-Wunused-value]` |
| `int (*q)[n] = (int (*)[n])p;` | — |
| `int (*q)[n] = p;` | `7 X incompatible pointer types initializing 'int (*)[n]' with an expression of type 'int *' [-Wincompatible-pointer-types]` |
| `int (*q)[n] = &v;` | — |
| `int (*q)[m] = &v;` | — |
| `int (*q)[3] = &v;` | — |
| `int (*q)[n] = &arr;` | — |
| `int (*q)[cn] = &arr;` | — |
| `int (*q)[4] = (int (*)[cn])p;` | — |
| `(int[n]){ 1 };` | `1 E variable-sized object may not be initialized` |
| `(int[n]){ };` | `9 P use of an empty initializer is a C23 extension [-Wc23-extensions]`<br>`1 W expression result unused [-Wunused-value]` |
| `(int[cn]){ 1 };` | `1 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]`<br>`1 W expression result unused [-Wunused-value]` |
| `(int (*)[n]){ p };` | `15 X incompatible pointer types initializing 'int (*)[n]' with an expression of type 'int *' [-Wincompatible-pointer-types]`<br>`1 W expression result unused [-Wunused-value]` |
| `i = (int[cn]){ 1 }[0];` | `5 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `(int[n])p;` | `1 E used type 'int[n]' where arithmetic or pointer type is required` |
| `(int[n])v;` | `1 E used type 'int[n]' where arithmetic or pointer type is required` |
| `v = 0;` | `3 E array type 'int[n]' is not assignable` |
| `v++;` | `2 E cannot increment value of type 'int[n]'` |
| `&v;` | `1 W expression result unused [-Wunused-value]` |
| `*v = 1;` | — |
| `v[0] = 1;` | — |
| `v[5] = 1;` | — |
| `int *q = v; q = v + 1;` | — |
| `int (*q)[n] = &v; q++;` | — |
| `int (*q)[n]; i = q - q;` | `20 W subtraction of pointers to type 'int[n]' of zero size has undefined behavior [-Wpointer-arith]` |
| `int (*q)[n]; sizeof *q;` | `14 W expression result unused [-Wunused-value]` |
| `int w[n]; w == v;` | `13 W array comparison always evaluates to false [-Wtautological-compare]`<br>`13 W equality comparison result unused [-Wunused-comparison]`<br>`13 N use '=' to turn this equality comparison into an assignment` |
| `typedef int T[n]; T x; n++; T y; sizeof(T);` | `34 W expression result unused [-Wunused-value]` |
| `typedef int T[n]; sizeof(T);` | `19 W expression result unused [-Wunused-value]` |
| `typedef int (*T)[n]; T x = &v;` | — |
| `typedef int T[cn]; _Static_assert(sizeof(T) == 12, "");` | `35 E static assertion expression is not an integral constant expression` |
| `typedef int T[n]; { typedef int T[n]; }` | — |
| `typedef int T[n]; typedef int T[n];` | `31 E redefinition of typedef for variably-modified type 'int[n]'`<br>`13 N previous definition is here` |
| `typedef int T[cn]; typedef int T[3];` | `32 E typedef redefinition with different types ('int[3]' vs 'int[cn]')`<br>`13 N previous definition is here` |
| `int x[n], *y = x, (*z)[n] = &x;` | — |
| `_Generic(v, int *: 1);` | `20 W expression result unused [-Wunused-value]` |
| `_Generic(v, int[n]: 1, default: 2);` | `13 E type 'int[n]' in generic association is a variably modified type` |
| `_Generic(&v, int (*)[n]: 1, default: 2);` | `14 E type 'int (*)[n]' in generic association is a variably modified type` |
| `_Generic(&v, int (*)[3]: 1, default: 2);` | `26 W expression result unused [-Wunused-value]` |
| `__builtin_types_compatible_p(int[n], int[3]);` | `1 W expression result unused [-Wunused-value]` |
| `__builtin_choose_expr(1, v, 0);` | `26 W expression result unused [-Wunused-value]` |
| `__typeof__(v) x;` | — |
| `static __typeof__(v) x;` | `22 E variable length array declaration cannot have 'static' storage duration` |
| `__typeof__(int[n]) x;` | — |
| `__typeof__(&v) x = &v;` | — |
| `__typeof__(sizeof v) x;` | — |
| `__typeof__(v) *x;` | — |
| `return (void)v;` | `1 P void function 'f' should not return void expression [-Wpedantic]` |
| `(void)sizeof(int[n = 2]);` | — |
| `__builtin_va_list ap; __builtin_va_arg(ap, int[n]);` | — |
| `__builtin_va_list ap; __builtin_va_arg(ap, int (*)[n]);` | — |
| `extern int g(int [n]); g(v);` | — |
| `extern int g(int [*]); g(v);` | — |
| `extern int g(int, int (*)[*]); g(1, &v);` | — |
| `int (*q)[n][m]; (*q)[1][1] = 2;` | — |
| `int x[n][m]; x[1][2] = 3; sizeof x[1];` | `27 W expression result unused [-Wunused-value]` |
| `i ? v : p;` | `9 W expression result unused [-Wunused-value]` |
| `i ? &v : (int (*)[m])p;` | `10 W expression result unused [-Wunused-value]` |
| `i ? &v : (int (*)[3])p;` | `10 W expression result unused [-Wunused-value]` |
| `struct { int a[n]; } x;` | `14 E fields must have a constant size: 'variable length array in structure' extension will never be supported` |
| `goto L; int x[n]; L: ;` | `1 E cannot jump from this goto statement to its label`<br>`13 N jump bypasses initialization of variable length array` |
| `switch (i) { int x[n]; case 1: ; }` | `24 E cannot jump from switch statement to this case label`<br>`18 N jump bypasses initialization of variable length array` |
| `L: ; int x[n]; goto L;` | — |
| `{ int x[n]; } goto L; L: ;` | — |
| `goto L; { int x[n]; L: ; }` | `1 E cannot jump from this goto statement to its label`<br>`15 N jump bypasses initialization of variable length array` |
| `goto L; typedef int T[n]; L: ;` | `1 E cannot jump from this goto statement to its label`<br>`21 N jump bypasses initialization of VLA typedef` |
| `goto L; int (*q)[n]; L: ;` | `1 E cannot jump from this goto statement to its label`<br>`15 N jump bypasses initialization of variable length array` |
| `switch (i) { case 1: ; int x[n]; case 2: ; }` | `34 E cannot jump from switch statement to this case label`<br>`28 N jump bypasses initialization of variable length array` |
| `goto L; int x[cn]; L: ;` | `1 E cannot jump from this goto statement to its label`<br>`13 N jump bypasses initialization of variable length array` |
| `while (sizeof(int[n])) { }` | — |
| `if (sizeof(int[n])) ;;` | `21 W if statement has empty body [-Wempty-body]`<br>`21 N put the semicolon on a separate line to silence this warning` |

### B.4a The texts of parts 4 and 5 met on the way

#### `4p-part4`: part 4

The input is the whole file.

| input | Clang 18 |
|---|---|
| `int f(void) { }` | `15 W non-void function does not return a value [-Wreturn-type]` |
| `int f(int a) { if (a) return 1; }` | `33 W non-void function does not return a value in all control paths [-Wreturn-type]` |
| `int f(int a) { while (a) ; }` | `28 W non-void function does not return a value [-Wreturn-type]` |
| `int f(int a) { while (1) ; }` | — |
| `int f(int a) { switch (a) { case 1: return 1; } }` | `49 W non-void function does not return a value in all control paths [-Wreturn-type]` |
| `int f(int a) { switch (a) { default: return 1; } }` | — |
| `enum E { A, B }; int f(enum E a) { switch (a) { case A: return 1; case B: return 2; } }` | — |
| `__attribute__((noreturn)) void die(void); int f(void) { die(); }` | — |
| `_Noreturn void f(void) { }` | `26 W function declared 'noreturn' should not return [-Winvalid-noreturn]` |
| `_Noreturn void f(int a) { if (a) return; for (;;) ; }` | `34 W function 'f' declared 'noreturn' should not return [-Winvalid-noreturn]` |
| `int f(void) { 1 = 2; }` | `17 E expression is not assignable` |
| `int bad[nope]; int f(void) { }` | `9 E use of undeclared identifier 'nope'` |
| `int f(void) { } int bad[nope];` | `15 W non-void function does not return a value [-Wreturn-type]`<br>`25 E use of undeclared identifier 'nope'` |
| `int f(void) { __builtin_unreachable(); }` | — |
| `int f(void) { goto L; L: ; }` | `28 W non-void function does not return a value [-Wreturn-type]` |
| `int f(int n) { goto L; int x[n]; L: return 1; }` | `16 E cannot jump from this goto statement to its label`<br>`28 N jump bypasses initialization of variable length array` |
| `void clean(int *); int f(int n) { goto L; __attribute__((cleanup(clean))) int x; L: return 1; }` | `35 E cannot jump from this goto statement to its label`<br>`79 N jump bypasses initialization of variable with __attribute__((cleanup))` |
| `void f(void) { __attribute__((fallthrough)); }` | `31 E fallthrough annotation is outside switch statement` |
| `void f(int i) { switch (i) { case 1: __attribute__((fallthrough)); i = 1; case 2: ; } }` | `38 E fallthrough annotation does not directly precede switch label` |
| `void f(int i) { switch (i) { case 1: i = 1; __attribute__((fallthrough)); case 2: ; } }` | — |
| `int f(void) { return f(); }` | — |
| `int main(void) { }` | — |
| `f() { }` | `1 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`2 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]` |
| `void f(void) { goto Z; goto B; goto A; }` | `21 E use of undeclared label 'Z'`<br>`29 E use of undeclared label 'B'`<br>`37 E use of undeclared label 'A'` |
| `void f(void) { goto Z; goto Z; { goto A; } }` | `21 E use of undeclared label 'Z'`<br>`39 E use of undeclared label 'A'` |
| `void f(void) { goto Z; nope; }` | `24 E use of undeclared identifier 'nope'`<br>`21 E use of undeclared label 'Z'` |
| `void f(void) { goto Z; } void g(void) { Z: ; }` | `21 E use of undeclared label 'Z'` |
| `void f(void) { __label__ Z; }` | `26 E use of undeclared label 'Z'` |
| `void f(void) { __label__ Z; goto Z; }` | `26 E use of undeclared label 'Z'` |
| `int f(void) { int x = f(); goto L; { L: ; int y; } return x; }` | — |

#### `4p-part5`: part 5

| input | Clang 18 |
|---|---|
| `asm("nop");` | `1 D call to undeclared function 'asm'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>gnu17: `1 P extension used [-Wlanguage-extension-token]` |
| `__asm__("nop");` | — |
| `__asm__ volatile ("nop" : "=r"(i) : "r"(j) : "memory");` | — |
| `({ 1; });` | `2 P use of GNU statement expression extension [-Wgnu-statement-expression]`<br>`4 W expression result unused [-Wunused-value]` |
| `i = ({ int x = 1; x; });` | `6 P use of GNU statement expression extension [-Wgnu-statement-expression]` |
| `goto *vp; L: vp = &&L;` | `6 P use of GNU indirect-goto extension [-Wgnu-label-as-value]`<br>`19 P use of GNU address-of-label extension [-Wgnu-label-as-value]` |
| `switch (i) { case 1 ... 3: ; }` | `21 P use of GNU case range extension [-Wgnu-case-range]` |
| `__label__ L; goto L; L: ;` | — |
| `__auto_type x = i;` | `1 P '__auto_type' is a GNU extension [-Wgnu-auto-type]` |
| `__auto_type x;` | `1 P '__auto_type' is a GNU extension [-Wgnu-auto-type]`<br>`13 E declaration of variable 'x' with deduced type '__auto_type' requires an initializer` |
| `register int x __asm__("eax");` | —<br>macOS: `24 E unknown register name 'eax' in asm` |
| `register int x __asm__("nope");` | `24 E unknown register name 'nope' in asm` |
| `int x __asm__("eax");` | `15 W ignored asm label 'eax' on automatic variable` |
| `void g(void) { }` | `14 E function definition is not allowed here` |
| `int g(void) { return 1; }` | `13 E function definition is not allowed here` |
| `^{ };` | `1 E blocks support disabled - compile with -fblocks or pick a deployment target that supports them`<br>`1 W expression result unused [-Wunused-value]`<br>macOS: `1 W expression result unused [-Wunused-value]` |
| `__attribute__((musttail)) return fv();` | `27 P void function 'f' should not return void expression [-Wpedantic]` |
| `__attribute__((noinline)) f0();` | `27 W attribute is ignored on this statement as it only applies to functions; use '[[clang::noinline]]' on statements [-Wignored-attributes]` |
| `__attribute__((aligned(4))) i = 1;` | `29 E expected identifier or '('` |
| `[[fallthrough]];` | `1 P [[]] attributes are a C23 extension [-Wc23-extensions]`<br>`3 E fallthrough annotation is outside switch statement` |
| `typeof(i) x;` | `1 D call to undeclared function 'typeof'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`10 E expected ';' after expression`<br>`11 E use of undeclared identifier 'x'`<br>gnu17: `1 P extension used [-Wlanguage-extension-token]` |
| `__typeof__(i) x;` | — |
| `i ?: j;` | `4 P use of GNU ?: conditional expression extension, omitting middle operand [-Wgnu-conditional-omitted-operand]`<br>`6 W expression result unused [-Wunused-value]` |
| `__builtin_unreachable();` | — |
| `__extension__ ({ 1; });` | `18 W expression result unused [-Wunused-value]` |
| `i = sizeof(struct { int a; });` | — |
| `static __thread int x;` | — |
| `__asm__ goto ("" : : : : L); L: ;` | — |

### B.5 Function definitions

#### `5-def`: definitions

The input is the whole file.

| input | Clang 18 |
|---|---|
| `int f(void) { return 1; } int f(void) { return 2; }` | `31 E redefinition of 'f'`<br>`5 N previous definition is here` |
| `int f(void) { return 1; } int f(int a) { return 2; }` | `31 E conflicting types for 'f'`<br>`5 N previous definition is here` |
| `int f(void); int f(void) { return 1; } int f(void);` | — |
| `int f(int); int f(int a) { return a; }` | — |
| `int f(int); int f(float a) { return a; }` | `17 E conflicting types for 'f'`<br>`5 N previous declaration is here` |
| `int f(int a) { return a; } int f(float);` | `32 E conflicting types for 'f'`<br>`5 N previous definition is here` |
| `int f(const int); int f(int a) { return a; }` | — |
| `int f(int); int f(const int a) { a = 1; return a; }` | `36 E cannot assign to variable 'a' with const-qualified type 'const int'`<br>`29 N variable 'a' declared const here` |
| `int f(int a); int f(int b) { return b; }` | — |
| `void f(int) { }` | `11 X omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]` |
| `void f(int, int b) { }` | `11 X omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]` |
| `void f(int, float) { }` | `11 X omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]`<br>`18 X omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]` |
| `void f(void *) { }` | `14 X omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]` |
| `void f(int a, ...) { }` | — |
| `void f(...) { }` | `8 E ISO C requires a named parameter before '...'` |
| `void f(void) { } int x = 1;` | — |
| `void f(void a) { }` | `13 E argument may not have 'void' type` |
| `void f(void, int a) { }` | `12 E 'void' must be the first and only parameter if specified`<br>`12 X omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]` |
| `void f(int a, int a) { }` | `19 E redefinition of parameter 'a'`<br>`12 N previous declaration is here`<br>`19 X omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]` |
| `struct I; void f(struct I a) { }` | `27 E variable has incomplete type 'struct I'`<br>`8 N forward declaration of 'struct I'` |
| `struct I; void f(struct I a);` | — |
| `struct I; void f(struct I) { }` | `26 E variable has incomplete type 'struct I'`<br>`8 N forward declaration of 'struct I'`<br>`26 X omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]` |
| `struct I; struct I f(void);` | — |
| `struct I; struct I f(void) { }` | `20 E incomplete result type 'struct I' in function definition`<br>`8 N forward declaration of 'struct I'` |
| `struct I; struct I { int a; } f(void) { struct I x = { 1 }; return x; }` | — |
| `enum N f(void) { return 0; }` | `6 P ISO C forbids forward references to 'enum' types [-Wpedantic]`<br>`8 E incomplete result type 'enum N' in function definition`<br>`6 N forward declaration of 'enum N'`<br>`25 E returning 'int' from a function with incompatible result type 'enum N'` |
| `void f(enum N a) { }` | `13 P ISO C forbids forward references to 'enum' types [-Wpedantic]`<br>`13 W declaration of 'enum N' will not be visible outside of this function [-Wvisibility]`<br>`15 E variable has incomplete type 'enum N'`<br>`13 N forward declaration of 'enum N'` |
| `typedef int F(void); F f { return 1; }` | `25 E expected ';' after top level declarator` |
| `typedef int F(int); F f { }` | `24 E expected ';' after top level declarator` |
| `typedef int F(void); F f;` | — |
| `int f { return 1; }` | `6 E expected ';' after top level declarator` |
| `int f = { 1 }` | `14 E expected ';' after top level declarator` |
| `int *f { }` | `7 E expected ';' after top level declarator` |
| `int (f)(void) { return 1; }` | — |
| `int (*f)(void) { return 1; }` | `15 E expected ';' after top level declarator` |
| `int f(void)[3] { }` | `6 E function cannot return array type 'int[3]'` |
| `int f(void)(void) { }` | `6 E function cannot return function type 'int (void)'` |
| `int f[3] { }` | `9 E expected ';' after top level declarator` |
| `typedef int A[3]; A f(void) { }` | `22 E function cannot return array type 'A' (aka 'int[3]')` |
| `typedef void V; V f(V) { }` | — |
| `typedef void V; void f(V) { }` | — |
| `typedef int f(void) { return 1; }` | `21 E function definition declared 'typedef'` |
| `register int f(void) { return 1; }` | `1 E illegal storage class on function` |
| `auto int f(void) { return 1; }` | `1 E illegal storage class on function` |
| `extern int f(void) { return 1; }` | — |
| `static int f(void) { return 1; }` | — |
| `_Thread_local int f(void) { return 1; }` | `1 E '_Thread_local' is only allowed on variable declarations` |
| `int f(static int a) { return a; }` | `7 E invalid storage class specifier in function declarator` |
| `int f(register int a) { return a; }` | — |
| `int f(register int a) { return *&a; }` | `33 E address of register variable requested` |
| `int f(auto int a) { return a; }` | `7 E invalid storage class specifier in function declarator` |
| `int f(int a = 1) { return a; }` | `13 E C does not support default arguments` |
| `int f(int a), g(int b) { return b; }` | `23 E expected ';' after top level declarator` |
| `int f, g(int b) { return b; }` | `16 E expected ';' after top level declarator` |
| `int f(int a) { return a; }, g;` | `27 E expected identifier or '('` |
| `int f(int a) { return a; } int g;` | — |
| `int f(int a) int g;` | `13 E expected ';' after top level declarator` |
| `int f(int a) ; { return a; }` | `16 E expected identifier or '('` |
| `inline int f(void) { return 1; }` | — |
| `inline int f(void);` | — |
| `inline int f(void); int g(void) { return f(); }` | `12 W inline function 'f' is not defined [-Wundefined-inline]`<br>`42 N used here` |
| `inline int f(void) { return 1; } int g(void) { return f(); }` | — |
| `inline int f(void) { static int x; return x++; }` | `22 W non-constant static local variable in inline function may be different in different files [-Wstatic-local-in-inline]`<br>`1 N use 'static' to give inline function 'f' internal linkage` |
| `inline int f(void) { static const int x = 1; return x; }` | — |
| `static inline int f(void) { static int x; return x++; }` | — |
| `static int y; inline int f(void) { return y; }` | `43 P static variable 'y' is used in an inline function with external linkage [-Wstatic-in-inline]`<br>`15 PN use 'static' to give inline function 'f' internal linkage`<br>`12 PN 'y' declared here` |
| `static int y; inline int f(void) { return sizeof y; }` | `50 P static variable 'y' is used in an inline function with external linkage [-Wstatic-in-inline]`<br>`15 PN use 'static' to give inline function 'f' internal linkage`<br>`12 PN 'y' declared here` |
| `static int y(void); inline int f(void) { return y(); } static int y(void) { return 1; }` | `49 P static function 'y' is used in an inline function with external linkage [-Wstatic-in-inline]`<br>`21 PN use 'static' to give inline function 'f' internal linkage`<br>`12 PN 'y' declared here` |
| `static int y; extern inline int f(void) { return y; }` | `50 P static variable 'y' is used in an inline function with external linkage [-Wstatic-in-inline]`<br>`12 PN 'y' declared here` |
| `static int y; inline int f(void) { return y; } extern int f(void);` | `43 P static variable 'y' is used in an inline function with external linkage [-Wstatic-in-inline]`<br>`15 PN use 'static' to give inline function 'f' internal linkage`<br>`12 PN 'y' declared here` |
| `static int y; inline int f(void) { return y; } int f(void);` | `43 P static variable 'y' is used in an inline function with external linkage [-Wstatic-in-inline]`<br>`15 PN use 'static' to give inline function 'f' internal linkage`<br>`12 PN 'y' declared here` |
| `static const int y = 1; inline int f(void) { return y; }` | `53 P static variable 'y' is used in an inline function with external linkage [-Wstatic-in-inline]`<br>`25 PN use 'static' to give inline function 'f' internal linkage`<br>`18 PN 'y' declared here` |
| `extern inline int f(void) { return 1; } int f(void) { return 2; }` | `45 E redefinition of 'f'`<br>`19 N previous definition is here` |
| `extern inline __attribute__((gnu_inline)) int f(void) { return 1; } int f(void) { return 2; }` | — |
| `inline int f(void) { return 1; } int f(void) { return 2; }` | `38 E redefinition of 'f'`<br>`12 N previous definition is here` |
| `static int f(void);` | — |
| `static int f(void); int g(void) { return f(); }` | `12 W function 'f' has internal linkage but is not defined [-Wundefined-internal]`<br>`42 N used here` |
| `static int f(void); int g(void) { return sizeof(f()); }` | — |
| `int f(void) { return 1; } static int f(void);` | `38 E static declaration of 'f' follows non-static declaration`<br>`5 N previous definition is here` |
| `static int f(void); int f(void) { return 1; }` | — |
| `_Noreturn void f(void) { }` | `26 W function declared 'noreturn' should not return [-Winvalid-noreturn]` |
| `_Noreturn int f(void) { for (;;) ; }` | — |
| `int f(void) { }` | `15 W non-void function does not return a value [-Wreturn-type]` |
| `int f(void) { for (;;) ; }` | — |
| `int f(int a) { if (a) return 1; }` | `33 W non-void function does not return a value in all control paths [-Wreturn-type]` |
| `void f() { } void g(void) { f(1); }` | `7 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`32 W too many arguments in call to 'f'`<br>`30 W passing arguments to 'f' without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `void f() { } void f(int);` | `7 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`6 W a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration [-Wdeprecated-non-prototype]`<br>`19 N conflicting prototype is here` |
| `void f() { } void f(void);` | `7 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]` |
| `void f(void); void f() { }` | `21 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]` |
| `void f(int); void f() { }` | `20 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`19 E conflicting types for 'f'`<br>`6 N previous declaration is here` |
| `void f(); void f(int a) { } void g(void) { f(); }` | `7 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`6 W a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition [-Wdeprecated-non-prototype]`<br>`16 N conflicting prototype is here`<br>`46 E too few arguments to function call, single argument 'a' was not specified`<br>`16 N 'f' declared here` |
| `void f(int a) { } void g(void) { f(); f(1, 2); }` | `36 E too few arguments to function call, single argument 'a' was not specified`<br>`6 N 'f' declared here`<br>`44 E too many arguments to function call, expected single argument 'a', have 2 arguments`<br>`6 N 'f' declared here` |
| `void f() { f(1); }` | `7 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`13 W passing arguments to 'f' without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f() { return f; }` | `6 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`18 D incompatible pointer to integer conversion returning 'int ()' from a function with result type 'int' [-Wint-conversion]` |
| `int f(int f) { return f; }` | — |
| `int f(void) { int f = 1; return f; }` | — |
| `struct { int a; } f(void) { }` | `29 W non-void function does not return a value [-Wreturn-type]` |
| `const int f(void) { return 1; }` | — |
| `int f(void) { return f(); }` | — |
| `int printf(const char *a, ...) { return 0; }` | — |
| `int strlen(int a) { return a; }` | `5 W incompatible redeclaration of library function 'strlen' [-Wincompatible-library-redeclaration]`<br>`5 N 'strlen' is a builtin with type 'unsigned long (const char *)'` |
| `void *malloc(unsigned long n) { return 0; }` | — |
| `int abs(int a) { return a; }` | — |
| `int __builtin_abs(int a) { return a; }` | `5 E definition of builtin function '__builtin_abs'` |
| `int f(int a[3]) { return sizeof a; }` | `33 W sizeof on array function parameter will return size of 'int *' instead of 'int[3]' [-Wsizeof-array-argument]`<br>`11 N declared here` |
| `int f(int a(void)) { return a(); }` | — |
| `__attribute__((noinline)) int f(void) { return 1; }` | — |
| `int f(void) __attribute__((noinline)) { return 1; }` | `28 W GCC does not allow 'noinline' attribute in this position on a function definition [-Wgcc-compat]` |
| `int f(void) { return 1; } int f(void) __attribute__((noreturn));` | — |
| `int f(void) { return 1; } __attribute__((weak)) int f(void);` | `42 W attribute declaration must precede definition [-Wignored-attributes]`<br>`5 N previous definition is here` |
| `int f(void) __attribute__((alias("g"))) { return 1; }` | `28 W GCC does not allow 'alias' attribute in this position on a function definition [-Wgcc-compat]`<br>`28 E definition 'f' cannot also be an alias` |
| `int f(void) { return 1; } int f(void) asm("x");` | `39 E expected function body after function declarator` |
| `__extension__ int f(void) { return 1; }` | — |
| `int f(void) { return 1; };` | `26 P extra ';' outside of a function [-Wextra-semi]` |
| `struct S { int a; } f(void) { struct S s = { 1 }; return s; } struct S s;` | — |
| `f(a, b) { return a; }` | `6 D parameter 'b' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`3 D parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`1 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`1 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int x; int x(void) { return 1; }` | `12 E redefinition of 'x' as different kind of symbol`<br>`5 N previous definition is here` |
| `int f(int a) { return a; } float f;` | `34 E redefinition of 'f' as different kind of symbol`<br>`5 N previous definition is here` |
| `int f(struct Q { int a; } b) { return b.a; }` | `14 W declaration of 'struct Q' will not be visible outside of this function [-Wvisibility]` |
| `int f(struct Q *a) { return 1; }` | `14 W declaration of 'struct Q' will not be visible outside of this function [-Wvisibility]` |
| `int f(void) { return 1 } int g(void) { return nope; }` | `23 E expected ';' after return statement`<br>`47 E use of undeclared identifier 'nope'` |
| `int f(int n, int a[n]) { return n; }` | — |
| `int f(nope a) { return a; }` | `7 E unknown type name 'nope'` |
| `int f(nope a, int b) { return b; }` | `7 E unknown type name 'nope'` |
| `int f(int a, nope) { return a; }` | `14 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]` |
| `nope f(void) { return 1; }` | `1 E unknown type name 'nope'` |
| `nope *f(void) { return 1; }` | `1 E unknown type name 'nope'`<br>`24 D incompatible integer to pointer conversion returning 'int' from a function with result type 'int *' [-Wint-conversion]` |
| `int f(int a, int b { return a; }` | `20 E expected ')'`<br>`6 N to match this '('`<br>`33 E expected function body after function declarator` |
| `int f(int a { return a; }` | `13 E expected ')'`<br>`6 N to match this '('`<br>`26 E expected function body after function declarator` |
| `int f(int a; int b) { return a; }` | `12 E expected ')'`<br>`6 N to match this '('`<br>`19 E expected ';' after top level declarator` |
| `int f(int a,) { return a; }` | `13 E expected parameter declarator` |
| `int f(int 1) { return 1; }` | `11 E expected ')'`<br>`6 N to match this '('`<br>`11 X omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]` |
| `int f(int, int) { return 1 = 2; }` | `10 X omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]`<br>`15 X omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]`<br>`28 E expression is not assignable` |
| `void f(int a) { a: ; } void f(int a) { nope; }` | `29 E redefinition of 'f'`<br>`6 N previous definition is here`<br>`40 E use of undeclared identifier 'nope'` |
| `_Alignas(16) int f(void) { return 1; }` | `1 E '_Alignas' attribute only applies to variables and fields` |
| `int f(void) { return 1; } typedef int f;` | `39 E redefinition of 'f' as different kind of symbol`<br>`5 N previous definition is here` |

#### `5-kr`: K&R definitions

The input is the whole file.

| input | Clang 18 |
|---|---|
| `int f(a) int a; { return a; }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a, b) int a, b; { return a + b; }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a, b) int b; int a; { return a + b; }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) { return a; }` | `7 D parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a, b) int a; { return a + b; }` | `10 D parameter 'b' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) int a, b; { return a; }` | `17 E parameter named 'b' is missing`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) int b; { return a; }` | `14 E parameter named 'b' is missing`<br>`7 D parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) int a; int a; { return a; }` | `21 E redefinition of parameter 'a'`<br>`14 N previous declaration is here`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) int a; float a; { return a; }` | `23 E redefinition of parameter 'a'`<br>`14 N previous declaration is here`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a, a) int a; { return a; }` | `10 E redefinition of parameter 'a'`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) int a = 1; { return a; }` | `15 E expected ';' at end of declaration`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) static int a; { return a; }` | `10 E invalid storage class specifier in function declarator`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) extern int a; { return a; }` | `10 E invalid storage class specifier in function declarator`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) register int a; { return a; }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) auto int a; { return a; }` | `10 E invalid storage class specifier in function declarator`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) typedef int a; { return a; }` | `10 E invalid storage class specifier in function declarator`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) _Thread_local int a; { return a; }` | `10 E invalid storage class specifier in function declarator`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) inline int a; { return a; }` | `10 E 'inline' can only appear on functions`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) int; { return a; }` | `10 E declaration does not declare a parameter`<br>`7 D parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) int a[3]; { return a[0]; }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) int a(); { return a(); }` | `15 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) int a[]; { return a[0]; }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) void a; { return 1; }` | `7 E argument may not have 'void' type`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `struct I; int f(a) struct I a; { return 1; }` | `29 E variable has incomplete type 'struct I'`<br>`8 N forward declaration of 'struct I'`<br>`15 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) struct S { int x; } a; { return a.x; }` | `17 W declaration of 'struct S' will not be visible outside of this function [-Wvisibility]`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) struct S; int a; { return a; }` | `17 W declaration of 'struct S' will not be visible outside of this function [-Wvisibility]`<br>`10 E declaration does not declare a parameter`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) a; { return a; }` | `10 E expected function body after function declarator`<br>`13 E expected identifier or '('` |
| `int f(a) const a; { return a; }` | `16 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) int a { return a; }` | `15 E expected ';' at end of declaration`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) int a;; { return a; }` | `16 E expected function body after function declarator`<br>`16 P extra ';' outside of a function [-Wextra-semi]`<br>`18 E expected identifier or '('` |
| `int f(a) int a; int f(void) { return a; }` | `21 E parameter named 'f' is missing`<br>`28 E expected ';' at end of declaration`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a,) int a; { return a; }` | `9 E expected identifier`<br>`6 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`10 E expected ';' after top level declarator`<br>`18 E expected identifier or '('` |
| `int f(a b) int a; { return a; }` | `7 E unknown type name 'a'`<br>`11 E expected ';' after top level declarator`<br>`19 E expected identifier or '('` |
| `int f(a, int b) int a; { return a; }` | `10 E expected identifier`<br>`6 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`16 E expected ';' after top level declarator`<br>`24 E expected identifier or '('` |
| `int f(int a, b) int b; { return a; }` | `14 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`16 E expected ';' after top level declarator`<br>`24 E expected identifier or '('` |
| `int f(a, ...) int a; { return a; }` | `10 E expected identifier`<br>`6 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`14 E expected ';' after top level declarator`<br>`22 E expected identifier or '('` |
| `int f(int) int a; { return 1; }` | `11 E expected ';' after top level declarator`<br>`19 E expected identifier or '('` |
| `int f(int a) int a; { return a; }` | `13 E expected ';' after top level declarator`<br>`21 E expected identifier or '('` |
| `int f(int a) int b; { return a; }` | `13 E expected ';' after top level declarator`<br>`21 E expected identifier or '('` |
| `int f(void) int a; { return 1; }` | `12 E expected ';' after top level declarator`<br>`20 E expected identifier or '('` |
| `int f() int a; { return 1; }` | `6 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`8 E expected ';' after top level declarator`<br>`16 E expected identifier or '('` |
| `int f(a);` | `7 E a parameter list without types is only allowed in a function definition` |
| `int f(a), g;` | `7 E a parameter list without types is only allowed in a function definition` |
| `int (*f)(a);` | `10 E a parameter list without types is only allowed in a function definition` |
| `int (*f(a))(b) int a; { return 0; }` | `13 E a parameter list without types is only allowed in a function definition`<br>`7 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `typedef int T; int f(T) int T; { return 1; }` | `24 E expected ';' after top level declarator`<br>`29 E redefinition of 'T' as different kind of symbol`<br>`13 N previous definition is here`<br>`32 E expected identifier or '('` |
| `typedef int T; int f(a, T) int a; { return 1; }` | `25 E unexpected type name 'T': expected identifier`<br>`25 D parameter 'T' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`20 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `typedef int T; int f(T a) int a; { return 1; }` | `26 E expected ';' after top level declarator`<br>`34 E expected identifier or '('` |
| `int f(f) int f; { return f; }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `void f(a) int a; { int a; }` | `24 E redefinition of 'a'`<br>`15 N previous definition is here`<br>`6 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `void f(a) int a; { { int a; } }` | `6 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `void f(a) int a : 3; { }` | `17 E expected ';' at end of declaration`<br>`19 E expected function body after function declarator`<br>`20 P extra ';' outside of a function [-Wextra-semi]`<br>`22 E expected identifier or '('` |
| `void f(a) int *a, a[3]; { }` | `19 E redefinition of parameter 'a'`<br>`16 N previous declaration is here`<br>`6 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `void f(a) _Alignas(16) int a; { }` | `11 E '_Alignas' attribute cannot be applied to a function parameter`<br>`6 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `void f(a) int a __attribute__((unused)); { }` | `6 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) float a; { return a; } int g(void) { return f(1); }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) char a; { return a; } int g(void) { return f(300); }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) int a; { return a; } int g(void) { return f(); }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`54 W too few arguments in call to 'f'` |
| `int f(a) int a; { return a; } int g(void) { return f(1, 2); }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`58 W too many arguments in call to 'f'` |
| `int f(a) int a; { return a; } int g(void) { return f("x"); }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`54 D incompatible pointer to integer conversion passing 'char[2]' to parameter of type 'int' [-Wint-conversion]` |
| `int f(a) int *a; { return *a; } int g(void) { return f(1.0); }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`56 E passing 'double' to parameter of incompatible type 'int *'` |
| `struct S { int a; } s; int f(a) int a; { return a; } int g(void) { return f(s); }` | `28 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`77 E passing 'struct S' to parameter of incompatible type 'int'` |
| `int f(a) float a; { return f(1) + f(1, 2) + f(); }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int g(void) { return f(1); } int f(a) int a; { return a; }` | `22 D call to undeclared function 'f'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`34 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(); int g(void) { return f(1, 2); } int f(a) int a; { return a; }` | `6 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`32 W passing arguments to 'f' without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`46 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`5 W a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition [-Wdeprecated-non-prototype]` |
| `int f(a) int a; { return a; } int (*p)(int) = f;` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) int a; { return a; } int (*p)(float) = f;` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`37 D incompatible function pointer types initializing 'int (*)(float)' with an expression of type 'int ()' [-Wincompatible-function-pointer-types]` |
| `int f(a) int a; { return a; } int (*p)() = f;` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`39 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]` |
| `int f(a) int a; { return a; } int (*p)(int, int) = f;` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) float a; { return 1; } int (*p)(float) = f; int (*q)(double) = f;` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`39 D incompatible function pointer types initializing 'int (*)(float)' with an expression of type 'int ()' [-Wincompatible-function-pointer-types]` |
| `int f(int); int f(a) int a; { return a; }` | `17 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(double); int f(a) float a; { return a; }` | `20 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(float); int f(a) float a; { return a; }` | `19 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`30 X promoted type 'double' of K&R function parameter is not compatible with the parameter type 'float' declared in a previous prototype [-Wknr-promoted-parameter]`<br>`12 N previous declaration is here` |
| `int f(char); int f(a) char a; { return a; }` | `18 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`28 X promoted type 'int' of K&R function parameter is not compatible with the parameter type 'char' declared in a previous prototype [-Wknr-promoted-parameter]`<br>`11 N previous declaration is here` |
| `int f(int); int f(a) char a; { return a; }` | `17 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(int); int f(a) float a; { return a; }` | `17 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`17 E conflicting types for 'f'`<br>`5 N previous declaration is here`<br>`17 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(int, int); int f(a) int a; { return a; }` | `22 E conflicting types for 'f'`<br>`5 N previous declaration is here`<br>`22 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(void); int f(a) int a; { return a; }` | `18 E conflicting types for 'f'`<br>`5 N previous declaration is here`<br>`18 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(int, ...); int f(a) int a; { return a; }` | `22 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(unsigned); int f(a) int a; { return a; }` | `22 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`22 E conflicting types for 'f'`<br>`5 N previous declaration is here`<br>`22 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(char *); int f(a) char a[]; { return 1; }` | `20 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(short); int f(a) short a; { return 1; }` | `19 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`30 X promoted type 'int' of K&R function parameter is not compatible with the parameter type 'short' declared in a previous prototype [-Wknr-promoted-parameter]`<br>`12 N previous declaration is here` |
| `int f(_Bool); int f(a) _Bool a; { return 1; }` | `19 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`30 X promoted type 'int' of K&R function parameter is not compatible with the parameter type '_Bool' declared in a previous prototype [-Wknr-promoted-parameter]`<br>`12 N previous declaration is here` |
| `int f(a) int a; { return a; } int f(int);` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`5 W a function declaration without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`35 N conflicting prototype is here` |
| `int f(a) float a; { return a; } int f(float);` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`5 W a function declaration without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`37 N conflicting prototype is here`<br>`37 E conflicting types for 'f'`<br>`5 N previous definition is here` |
| `int f(a) float a; { return a; } int f(double);` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`5 W a function declaration without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`37 N conflicting prototype is here` |
| `int f(a) char a; { return a; } int f(char);` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`5 W a function declaration without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`36 N conflicting prototype is here`<br>`36 E conflicting types for 'f'`<br>`5 N previous definition is here` |
| `int f(a) char a; { return a; } int f(int);` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`5 W a function declaration without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`36 N conflicting prototype is here` |
| `int f(a) int a; { return a; } int f(int, int);` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`5 W a function declaration without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`35 N conflicting prototype is here`<br>`35 E conflicting types for 'f'`<br>`5 N previous definition is here` |
| `int f(a) int a; { return a; } int f(void);` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`35 E conflicting types for 'f'`<br>`5 N previous definition is here` |
| `int f(a) int a; { return a; } int f();` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`36 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]` |
| `int f(); int f(a) int a; { return a; }` | `6 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`14 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`5 W a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition [-Wdeprecated-non-prototype]` |
| `int f(a) int a; { return a; } int f(a) int a; { return a; }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`35 E redefinition of 'f'`<br>`5 N previous definition is here`<br>`35 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`5 W a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent definition [-Wdeprecated-non-prototype]` |
| `int f(a) float a; { return 1; } int f(float); int g(void) { return f(1); }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`5 W a function declaration without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`37 N conflicting prototype is here`<br>`37 E conflicting types for 'f'`<br>`5 N previous definition is here` |
| `int f(a) int a; { return a; } void h(void) { int f(int); int f(float); }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`5 W a function declaration without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`50 N conflicting prototype is here`<br>`62 E conflicting types for 'f'`<br>`50 N previous declaration is here` |
| `int f() { return 1; } int g(void) { return f(1); }` | `6 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`47 W too many arguments in call to 'f'`<br>`45 W passing arguments to 'f' without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f() { return 1; } int f(int);` | `6 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`5 W a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration [-Wdeprecated-non-prototype]`<br>`27 N conflicting prototype is here` |
| `int f(int a); int f() { return 1; }` | `20 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]`<br>`19 E conflicting types for 'f'`<br>`5 N previous declaration is here` |
| `int (f)(a) int a; { return a; }` | `6 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) int (*a)(int); { return a(1); }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `void f(n, a) int n; int a[n]; { }` | `6 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `void f(a) enum { X } a; { a = X; }` | `11 W declaration of 'enum (unnamed at t.c:1:11)' will not be visible outside of this function [-Wvisibility]`<br>`31 E use of undeclared identifier 'X'`<br>`6 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `static f(a) { return a; }` | `10 D parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`8 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`8 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `f(a) { return a; }` | `3 D parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`1 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`1 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `f() { return 1; }` | `1 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`2 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]` |
| `long f(a) long a; { return a; } int g(void) { return f(1) + f(i); }` | `6 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`63 E use of undeclared identifier 'i'` |
| `int f(a) int b; int a; { return a; }` | `14 E parameter named 'b' is missing`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f(a) nope a; { return a; }` | `10 E expected function body after function declarator`<br>`18 E expected identifier or '('` |
| `int f(a, b) nope a; int b; { return b; }` | `13 E expected function body after function declarator`<br>`28 E expected identifier or '('` |

#### `5-main`: `main`

The input is the whole file.

| input | Clang 18 |
|---|---|
| `int main(void) { }` | — |
| `int main() { }` | `9 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]` |
| `main() { }` | `1 D type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`5 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]` |
| `void main(void) { }` | `1 E 'main' must return 'int'`<br>gnu17: `1 X return type of 'main' is not 'int' [-Wmain-return-type]`<br>`1 N change return type to 'int'` |
| `float main(void) { }` | `1 E 'main' must return 'int'`<br>gnu17: `1 X return type of 'main' is not 'int' [-Wmain-return-type]`<br>`1 N change return type to 'int'`<br>`20 W non-void function does not return a value [-Wreturn-type]` |
| `int main(int a) { }` | `5 W only one parameter on 'main' declaration [-Wmain]` |
| `int main(int a, char **b) { }` | — |
| `int main(int a, char *b[]) { }` | — |
| `int main(int a, char **b, char **c) { }` | — |
| `int main(int a, char **b, char **c, char **d) { }` | `5 E too many parameters (4) for 'main': must be 0, 2, or 3`<br>macOS: — |
| `int main(int a, char **b, char **c, char **d, int e) { }` | `5 E too many parameters (5) for 'main': must be 0, 2, or 3` |
| `int main(float a) { }` | `5 E first parameter of 'main' (argument count) must be of type 'int'` |
| `int main(int a, int b) { }` | `5 E second parameter of 'main' (argument array) must be of type 'char **'` |
| `int main(int a, const char **b) { }` | — |
| `int main(int a, char *const *b) { }` | — |
| `int main(int a, char b[3][3]) { }` | `5 E second parameter of 'main' (argument array) must be of type 'char **'` |
| `static int main(void) { }` | `1 W 'main' should not be declared static [-Wmain]` |
| `inline int main(void) { }` | `1 E 'main' is not allowed to be declared inline` |
| `extern int main(void) { }` | — |
| `_Noreturn int main(void) { for (;;) ; }` | `1 X 'main' is not allowed to be declared _Noreturn [-Wmain]`<br>`1 N remove '_Noreturn'` |
| `int main(int a, ...) { }` | `5 X 'main' is not allowed to be declared variadic [-Wmain]`<br>`5 W only one parameter on 'main' declaration [-Wmain]` |
| `int main;` | `1 W variable named 'main' with external linkage has undefined behavior [-Wmain]` |
| `static int main;` | — |
| `void f(void) { int main; }` | — |
| `void f(void) { int main(void); main(); }` | — |
| `void main(void);` | `1 E 'main' must return 'int'`<br>gnu17: `1 X return type of 'main' is not 'int' [-Wmain-return-type]`<br>`1 N change return type to 'int'` |
| `int main(a, b) int a; char **b; { }` | `5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int main(void) { return 1.5; }` | `25 W implicit conversion from 'double' to 'int' changes value from 1.5 to 1 [-Wliteral-conversion]` |
| `const int main(void) { }` | `7 E 'main' must return 'int'`<br>gnu17: — |
| `typedef int T; T main(void) { }` | — |
| `unsigned main(void) { }` | `1 E 'main' must return 'int'`<br>gnu17: `1 X return type of 'main' is not 'int' [-Wmain-return-type]`<br>`1 N change return type to 'int'`<br>`23 W non-void function does not return a value [-Wreturn-type]` |
| `long main(void) { }` | `1 E 'main' must return 'int'`<br>gnu17: `1 X return type of 'main' is not 'int' [-Wmain-return-type]`<br>`1 N change return type to 'int'`<br>`19 W non-void function does not return a value [-Wreturn-type]` |
| `_Bool main(void) { }` | `1 E 'main' must return 'int'`<br>gnu17: `1 X return type of 'main' is not 'int' [-Wmain-return-type]`<br>`1 N change return type to 'int'`<br>`20 W non-void function does not return a value [-Wreturn-type]` |
| `int main(void) { if (0) return 1; }` | — |
| `struct S { int a; } main(void) { }` | `1 E 'main' must return 'int'`<br>gnu17: `1 X return type of 'main' is not 'int' [-Wmain-return-type]`<br>`1 N change return type to 'int'`<br>`34 W non-void function does not return a value [-Wreturn-type]` |
| `int main(void) { return (void)0; }` | `25 E returning 'void' from a function with incompatible result type 'int'` |
| `static inline int main(void) { }` | `1 W 'main' should not be declared static [-Wmain]`<br>`8 E 'main' is not allowed to be declared inline` |
| `_Thread_local int main;` | `1 W variable named 'main' with external linkage has undefined behavior [-Wmain]` |
| `int main(void); int main(int a, char **b) { }` | `21 E conflicting types for 'main'`<br>`5 N previous declaration is here` |
| `int (main)(void) { }` | — |
| `int main(int, char **) { }` | `13 X omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]`<br>`22 X omitting the parameter name in a function definition is a C23 extension [-Wc23-extensions]` |
| `int main(unsigned a, char **b) { }` | `5 E first parameter of 'main' (argument count) must be of type 'int'` |
| `int main(int a, void *b) { }` | `5 E second parameter of 'main' (argument array) must be of type 'char **'` |
| `enum E { A } main(void) { }` | `1 E 'main' must return 'int'`<br>gnu17: `1 X return type of 'main' is not 'int' [-Wmain-return-type]`<br>`1 N change return type to 'int'`<br>`27 W non-void function does not return a value [-Wreturn-type]` |
| `_Atomic int main(void) { }` | `9 E 'main' must return 'int'`<br>gnu17: `9 X return type of 'main' is not 'int' [-Wmain-return-type]`<br>`26 W non-void function does not return a value [-Wreturn-type]` |

### B.6 `__func__`

#### `6-file`: outside and in definitions

The input is the whole file.

| input | Clang 18 |
|---|---|
| `const char *q = __func__;` | `17 W predefined identifier is only valid inside function [-Wpredefined-identifier-outside-function]` |
| `const char *q = __FUNCTION__;` | `17 W predefined identifier is only valid inside function [-Wpredefined-identifier-outside-function]` |
| `const char *q = __PRETTY_FUNCTION__;` | `17 W predefined identifier is only valid inside function [-Wpredefined-identifier-outside-function]` |
| `char q[] = __func__;` | `12 W predefined identifier is only valid inside function [-Wpredefined-identifier-outside-function]`<br>`6 E array initializer must be an initializer list or string literal` |
| `int x = sizeof __func__;` | `16 W predefined identifier is only valid inside function [-Wpredefined-identifier-outside-function]` |
| `_Static_assert(sizeof __func__ == 1, "");` | `23 W predefined identifier is only valid inside function [-Wpredefined-identifier-outside-function]` |
| `_Static_assert(sizeof __PRETTY_FUNCTION__ == 10, "");` | `23 W predefined identifier is only valid inside function [-Wpredefined-identifier-outside-function]` |
| `void f(int a[sizeof __func__]) { }` | `21 W predefined identifier is only valid inside function [-Wpredefined-identifier-outside-function]` |
| `void f(int a[sizeof __func__]);` | `21 W predefined identifier is only valid inside function [-Wpredefined-identifier-outside-function]` |
| `int f(int a) { return sizeof __PRETTY_FUNCTION__; } _Static_assert(1, "");` | — |
| `int (*f(int a, char *b))(void) { _Static_assert(sizeof __PRETTY_FUNCTION__ == sizeof "int (*f(int, char *))(void)", ""); return 0; }` | — |
| `int f(a, b) int a; char *b; { _Static_assert(sizeof __PRETTY_FUNCTION__ == sizeof "int f(int, char *)", ""); return 0; }` | `46 E static assertion failed due to requirement 'sizeof __PRETTY_FUNCTION__ == sizeof "int f(int, char *)"': `<br>`73 N expression evaluates to '8 == 19'`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]` |
| `int f() { _Static_assert(sizeof __PRETTY_FUNCTION__ == sizeof "int f()", ""); return 0; }` | `6 P a function declaration without a prototype is deprecated in all versions of C [-Wstrict-prototypes]` |
| `static inline int f(int a, ...) { _Static_assert(sizeof __PRETTY_FUNCTION__ == sizeof "int f(int, ...)", ""); return 0; }` | — |
| `struct S { int a; } f(const int *p) { _Static_assert(sizeof __PRETTY_FUNCTION__ == sizeof "struct S f(const int *)", ""); return (struct S){ 1 }; }` | — |
| `typedef int T; T f(T a) { _Static_assert(sizeof __PRETTY_FUNCTION__ == sizeof "T f(T)", ""); return 0; }` | — |
| `int __func__;` | `5 E expected identifier or '('` |
| `void f(void) { struct { int a[sizeof __func__]; } x; _Static_assert(sizeof x == 2 * sizeof(int), ""); }` | — |
| `void f(int a) __attribute__((unused)); struct { int a[sizeof __func__]; } y;` | `62 W predefined identifier is only valid inside function [-Wpredefined-identifier-outside-function]` |

#### `6-func`: in a body

| input | Clang 18 |
|---|---|
| `const char *q = __func__;` | — |
| `const char *q = __FUNCTION__;` | — |
| `const char *q = __PRETTY_FUNCTION__;` | — |
| `static const char *q = __func__;` | — |
| `static const char q[] = __func__;` | `19 E array initializer must be an initializer list or string literal` |
| `char q[] = __func__;` | `6 E array initializer must be an initializer list or string literal` |
| `char q[] = __FUNCTION__;` | `6 E array initializer must be an initializer list or string literal` |
| `char q[5] = __func__;` | `6 E array initializer must be an initializer list or string literal` |
| `const char q[] = { __func__ };` | `20 D incompatible pointer to integer conversion initializing 'const char' with an expression of type 'const char[2]' [-Wint-conversion]` |
| `char *q = __func__;` | `7 X initializing 'char *' with an expression of type 'const char[2]' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]` |
| `const char *q = "a" __func__;` | `20 E expected ';' at end of declaration` |
| `const char *q = "a" __FUNCTION__;` | `20 E expected ';' at end of declaration` |
| `const char *q = __func__ "a";` | `25 E expected ';' at end of declaration` |
| `const char *q = __FUNCTION__ "a";` | `29 E expected ';' at end of declaration` |
| `int x[sizeof __func__]; _Static_assert(sizeof x == 2 * sizeof(int), "");` | — |
| `_Static_assert(sizeof __func__ == 2, "");` | — |
| `_Static_assert(sizeof __PRETTY_FUNCTION__ == 13, "");` | — |
| `__func__[0] = 1;` | `13 E read-only variable is not assignable` |
| `__func__ = 0;` | `10 E read-only variable is not assignable` |
| `&__func__;` | `1 W expression result unused [-Wunused-value]` |
| `const char (*q)[2] = &__func__;` | — |
| `int __func__;` | `5 E expected identifier or '('` |
| `int __func__ = 1; __func__ = 2;` | `5 E expected identifier or '('`<br>`28 E read-only variable is not assignable` |
| `extern int __func__;` | `12 E expected identifier or '('` |
| `{ int __func__ = 1; }` | `7 E expected identifier or '('` |
| `char c2 = __func__[5];` | `11 W array index 5 is past the end of the array (that has type 'const char[2]') [-Warray-bounds]` |
| `_Static_assert(__func__[0] == 102, "");` | `16 P expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]` |
| `static char c2 = __func__[0];` | — |
| `switch (i) { case __func__[0]: ; }` | `19 P expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]` |
| `if (__func__ == __func__) { }` | — |
| `if (__func__) { }` | — |
| `__func__;` | `1 W expression result unused [-Wunused-value]` |
| `_Generic(__func__, const char *: 1, char *: 2);` | `34 W expression result unused [-Wunused-value]` |
| `_Generic(&__func__, const char (*)[2]: 1);` | `40 W expression result unused [-Wunused-value]` |
| `const char *q = L__FUNCTION__;` | `17 E use of undeclared identifier 'L__FUNCTION__'` |
| `const char *q = __FUNCSIG__;` | `17 E use of undeclared identifier '__FUNCSIG__'` |
| `struct { char a[4]; } q = { __func__ };` | `29 D incompatible pointer to integer conversion initializing 'char' with an expression of type 'const char[2]' [-Wint-conversion]` |
| `i = __func__;` | `3 D incompatible pointer to integer conversion assigning to 'int' from 'const char[2]' [-Wint-conversion]` |
| `goto __func__; __func__: ;` | `6 E expected identifier`<br>`24 E expected ';' after expression`<br>`6 W expression result unused [-Wunused-value]`<br>`16 W expression result unused [-Wunused-value]` |
| `__builtin_strlen(__func__) == 1 ? (void)0 : (void)0;` | — |
| `_Static_assert(__builtin_strlen(__func__) == 1, "");` | — |
| `const char *q = __builtin_FUNCTION();` | — |
| `const char *q = (__func__);` | — |
| `char q[] = (__func__);` | `6 E array initializer must be an initializer list or string literal` |

### B.7 Expressions in a body

#### `7-complit`: compound literals

| input | Clang 18 |
|---|---|
| `int *q = (int[]){ i, j };` | — |
| `int *q = &(int){ i };` | — |
| `static int *q = &(int){ 1 };` | `17 E initializer element is not a compile-time constant` |
| `static int *q = (int[]){ i };` | `17 E initializer element is not a compile-time constant` |
| `static int x = (int){ 1 };` | — |
| `struct S t = (struct S){ i, j };` | — |
| `static struct S t = (struct S){ 1, 2 };` | — |
| `(int){ i } = 1;` | — |
| `(int[2]){ i }[1] = 2;` | — |
| `(const int){ 1 } = 2;` | `18 E read-only variable is not assignable` |
| `int x[2] = (int[2]){ 1, 2 };` | `5 P initialization of an array of type 'int[2]' from a compound literal of type 'int[2]' is a GNU extension [-Wgnu-compound-literal-initializer]` |
| `char *q = (char[]){ "abc" };` | — |
| `(void){ 1 };` | `1 E variable has incomplete type 'void'` |
| `(struct I){ 1 };` | `1 E variable has incomplete type 'struct I'`<br>`prelude N forward declaration of 'struct I'` |
| `(int[]){ };` | `8 P use of an empty initializer is a C23 extension [-Wc23-extensions]`<br>`8 P zero size arrays are an extension [-Wzero-length-array]`<br>`1 W expression result unused [-Wunused-value]` |
| `(int(void)){ 1 };` | `12 E illegal initializer type 'int (void)'` |
| `sizeof((int[]){ 1, 2, 3 });` | `1 W expression result unused [-Wunused-value]` |
| `_Static_assert(sizeof((int[]){ 1, 2, 3 }) == 12, "");` | — |
| `(static int){ 1 };` | `2 E expected expression` |
| `(const struct S){ .b = i };` | `1 W expression result unused [-Wunused-value]` |
| `for (struct S *q = &(struct S){ i }; ; ) ;` | — |
| `ps = &(struct S){ i }; ps = &(struct S){ j };` | — |
| `int x = (int){ (int){ i } };` | — |
| `p = (int[]){ [2] = i };` | — |
| `static const int *q = &(const int){ 1 };` | `23 E initializer element is not a compile-time constant` |
| `(int *){ &i };` | `1 W expression result unused [-Wunused-value]` |
| `f1((int){ 1 });` | — |
| `if ((int){ 1 }) { }` | — |
| `struct { int *q; } t = { (int[]){ i } };` | — |
| `static struct { int *q; } t = { (int[]){ 1 } };` | `33 E initializer element is not a compile-time constant` |

#### `7-complit2`: compound literals at file scope

The input is the whole file.

| input | Clang 18 |
|---|---|
| `int *q = &(int){ 1 };` | — |
| `static int *q = (int[]){ 1 };` | — |
| `void f(void) { static int *q = (int[]){ 1 }; }` | `32 E initializer element is not a compile-time constant` |

#### `7-const`: initializers and constants

| input | Clang 18 |
|---|---|
| `int x = i;` | — |
| `const int cx = i; int y = cx;` | — |
| `static int x = ci + 1;` | — |
| `const int cx = 3; static int y = cx + 1;` | — |
| `const int cx = 3; static int *y = &cx;` | `31 X initializing 'int *' with an expression of type 'const int *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]`<br>`35 E initializer element is not a compile-time constant` |
| `static const int cx = 3; static const int *y = &cx;` | — |
| `static int x; static int *y = &x + 1;` | — |
| `static int x[3]; static int *y = &x[1];` | — |
| `static int x[3]; static long y = &x[1] - &x[0];` | — |
| `static int x; static int y = x;` | `30 E initializer element is not a compile-time constant` |
| `extern int x; static int *y = &x;` | — |
| `static int *y = &(*p);` | `17 E initializer element is not a compile-time constant` |
| `static int y = sizeof(struct S);` | — |
| `static int (*y)(int) = f1;` | — |
| `static void (*y)(void) = f;` | — |
| `static struct S x = { 1, 2 }; static int *y = &x.b;` | — |
| `const struct S cx = { 1, 2 }; static int y = cx.b;` | — |
| `const int cx[2] = { 1, 2 }; static int y = cx[1];` | — |
| `static const double cd2 = 1.5; static int y = cd2;` | — |
| `const double cd2 = 1.5; int x[(int)cd2]; static int z[(int)cd2];` | `53 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |
| `enum { A9 = 3 }; static int y = A9;` | — |
| `L: ; static void *y = &&L;` | `23 P use of GNU address-of-label extension [-Wgnu-label-as-value]` |
| `L: ; static int y = &&L - &&L;` | `21 P use of GNU address-of-label extension [-Wgnu-label-as-value]`<br>`27 P use of GNU address-of-label extension [-Wgnu-label-as-value]`<br>`25 P arithmetic on pointers to void is a GNU extension [-Wgnu-pointer-arith]` |
| `static void *y = &&L; L: ;` | `18 P use of GNU address-of-label extension [-Wgnu-label-as-value]` |
| `static int y = i++;` | `17 E initializer element is not a compile-time constant` |
| `static int y = (i, 1);` | `18 E initializer element is not a compile-time constant`<br>`17 W left operand of comma operator has no effect [-Wunused-value]` |
| `static _Bool y = &i;` | `19 W address of 'i' will always evaluate to 'true' [-Wpointer-bool-conversion]` |
| `static int y = &i != 0;` | `17 W comparison of address of 'i' not equal to a null pointer is always true [-Wtautological-pointer-compare]` |
| `static char *y = "abc" + 1;` | `24 W adding 'int' to a string does not append to the string [-Wstring-plus-int]`<br>`24 N use array indexing to silence this warning` |
| `const int cx = 3; switch (i) { case cx: ; }` | `37 P expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]` |
| `const int cx = 3; struct { int a : cx; } y;` | `36 P expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]` |
| `const int cx = 3; enum { A9 = cx };` | `31 P expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]` |
| `const int cx = 3; _Static_assert(cx == 3, "");` | `34 P expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]` |
| `const int cx = i; _Static_assert(cx == 3, "");` | `34 E static assertion expression is not an integral constant expression`<br>`34 N initializer of 'cx' is not a constant expression`<br>`11 N declared here` |
| `const int cx = 3; int y[] = { [cx] = 1 };` | `32 P expression is not an integer constant expression; folding it to a constant is a GNU extension [-Wgnu-folding-constant]` |
| `const int cx = 3; int y = 1 << (cx * 20);` | `29 W shift count >= width of type [-Wshift-count-overflow]` |
| `const int cx = 0; i = 1 / cx;` | `25 W division by zero is undefined [-Wdivision-by-zero]` |
| `const int cx = 5; i = arr[cx];` | `23 W array index 5 is past the end of the array (that has type 'int[3]') [-Warray-bounds]`<br>`prelude N array 'arr' declared here` |
| `int cx = 5; i = arr[cx];` | — |
| `static const int cx = 5; i = arr[cx];` | `30 W array index 5 is past the end of the array (that has type 'int[3]') [-Warray-bounds]`<br>`prelude N array 'arr' declared here` |
| `const int cx; static int y = cx;` | `30 E initializer element is not a compile-time constant` |
| `int x; const int cx = x; static int y = cx;` | `41 E initializer element is not a compile-time constant` |
| `const int cx = 300; char y = cx;` | `30 W implicit conversion from 'const int' to 'char' changes value from 300 to 44 [-Wconstant-conversion]` |
| `int cx = 300; char y = cx;` | — |
| `const int cx = cx;` | — |
| `const int cx = 3; int *q = cx - 3;` | `24 D incompatible integer to pointer conversion initializing 'int *' with an expression of type 'int' [-Wint-conversion]` |
| `const int cx = 0; int *q = cx;` | `24 D incompatible integer to pointer conversion initializing 'int *' with an expression of type 'const int' [-Wint-conversion]` |
| `volatile const int cx = 3; static int y = cx;` | `43 E initializer element is not a compile-time constant` |
| `const int cx = 3; __builtin_choose_expr(cx, 1, 2);` | `41 E '__builtin_choose_expr' requires a constant expression` |
| `const float cx = 3; static int y[(int)cx];` | `32 X variable length array folded to constant array as an extension [-Wgnu-folding-constant]` |

#### `7-dangling`: dangling `else`

| input | Clang 18 |
|---|---|
| `if (i) if (j) ; else ;` | `17 W add explicit braces to avoid dangling else [-Wdangling-else]` |
| `if (i) if (j) k = 1; else k = 2;` | `22 W add explicit braces to avoid dangling else [-Wdangling-else]` |
| `if (i) { if (j) k = 1; else k = 2; }` | — |
| `if (i) if (j) k = 1; else k = 2; else k = 3;` | — |
| `if (i) for (;;) if (j) k = 1; else k = 2;` | `31 W add explicit braces to avoid dangling else [-Wdangling-else]` |
| `if (i) while (j) if (k) ; else ;` | `27 W add explicit braces to avoid dangling else [-Wdangling-else]` |
| `if (i) L: if (j) k = 1; else k = 2;` | — |
| `if (i) if (j) k = 1; else if (k) k = 2; else k = 3;` | `22 W add explicit braces to avoid dangling else [-Wdangling-else]` |
| `if (i) k = 1; else if (j) k = 2; else k = 3;` | — |
| `if (i) k = 1; else if (j) if (k) k = 2; else k = 3;` | `41 W add explicit braces to avoid dangling else [-Wdangling-else]` |
| `for (;;) if (j) k = 1; else k = 2;` | — |
| `if (i) do if (j) k = 1; else k = 2; while (0);` | — |
| `if (i) if (j) if (k) k = 1; else k = 2;` | `29 W add explicit braces to avoid dangling else [-Wdangling-else]` |
| `if (i) switch (j) case 1: if (k) k = 1; else k = 2;` | — |

#### `7-empty`: empty bodies

| input | Clang 18 |
|---|---|
| `if (i) ;` | `8 W if statement has empty body [-Wempty-body]`<br>`8 N put the semicolon on a separate line to silence this warning` |
| `if (i) ⏎ ;` | — |
| `if (i) ; else j = 1;` | — |
| `if (i) j = 1; else ;` | — |
| `if (i) { } else ;` | — |
| `if (i) ; else ;` | — |
| `if (i) {}` | — |
| `while (i) ;` | — |
| `while (i) ; { j = 1; }` | `11 W while loop has empty body [-Wempty-body]`<br>`11 N put the semicolon on a separate line to silence this warning` |
| `while (i) ; ⏎ { j = 1; }` | `1:11 W while loop has empty body [-Wempty-body]`<br>`1:11 N put the semicolon on a separate line to silence this warning` |
| `while (i) ; ⏎   j = 1;` | `1:11 W while loop has empty body [-Wempty-body]`<br>`1:11 N put the semicolon on a separate line to silence this warning` |
| `while (i) ; ⏎ j = 1;` | — |
| `  while (i) ; ⏎ j = 1;` | — |
| `while (i) ; j = 1;` | `11 W while loop has empty body [-Wempty-body]`<br>`11 N put the semicolon on a separate line to silence this warning` |
| `while (i) ⏎ ; ⏎ { j = 1; }` | — |
| `for (;;) ;` | — |
| `for (; i; ) ; { j = 1; }` | `13 W for loop has empty body [-Wempty-body]`<br>`13 N put the semicolon on a separate line to silence this warning` |
| `for (; i; ) ; ⏎   j = 1;` | `1:13 W for loop has empty body [-Wempty-body]`<br>`1:13 N put the semicolon on a separate line to silence this warning` |
| `for (; i; ) ; ⏎ j = 1;` | — |
| `for (; i; ) ; ;` | `13 W for loop has empty body [-Wempty-body]`<br>`13 N put the semicolon on a separate line to silence this warning` |
| `while (i) ; ;` | `11 W while loop has empty body [-Wempty-body]`<br>`11 N put the semicolon on a separate line to silence this warning` |
| `while (i) ; }` | `end:1 E extraneous closing brace ('}')` |
| `do ; while (i);` | — |
| `do ; while (i); { }` | — |
| `switch (i) ;` | `12 W switch statement has empty body [-Wempty-body]`<br>`12 N put the semicolon on a separate line to silence this warning` |
| `switch (i) ⏎ ;` | — |
| `if (i) \ ⏎ ;` | `1:8 W if statement has empty body [-Wempty-body]`<br>`1:8 N put the semicolon on a separate line to silence this warning` |
| `#define E1 ⏎ if (i) E1;` | — |
| `#define E1 ; ⏎ if (i) E1` | — |
| `#define E2(x) ⏎ if (i) E2(1);` | — |
| `#define I(c) if (c) ; ⏎ I(i)` | — |
| `while (i) ; int x;` | `11 W while loop has empty body [-Wempty-body]`<br>`11 N put the semicolon on a separate line to silence this warning` |
| `if (i) ; { j = 1; }` | `8 W if statement has empty body [-Wempty-body]`<br>`8 N put the semicolon on a separate line to silence this warning` |
| `if (f1(1), ⏎  i) ;` | `2:5 W if statement has empty body [-Wempty-body]`<br>`2:5 N put the semicolon on a separate line to silence this warning` |
| `if (f1(1) ⏎ ) ;` | `2:3 W if statement has empty body [-Wempty-body]`<br>`2:3 N put the semicolon on a separate line to silence this warning` |
| `while (i) ; { }` | `11 W while loop has empty body [-Wempty-body]`<br>`11 N put the semicolon on a separate line to silence this warning` |
| `L: while (i) ; { }` | — |
| `if (j) while (i) ; { }` | — |
| `while (i) __extension__ 1 ? (void)0 : (void)0; { }` | — |
| `while (i) L: ; { }` | — |
| `if (i) L: ;` | — |
| `while (0) ; { }` | `11 W while loop has empty body [-Wempty-body]`<br>`11 N put the semicolon on a separate line to silence this warning` |
| `for (;;) ; L: { }` | `10 W for loop has empty body [-Wempty-body]`<br>`10 N put the semicolon on a separate line to silence this warning` |

#### `7-more`: more

| input | Clang 18 |
|---|---|
| `*p == 1 && (*p)++;` | — |
| `i++ + i++;` | `5 W expression result unused [-Wunused-value]`<br>`2 W multiple unsequenced modifications to 'i' [-Wunsequenced]` |
| `i = i++ + 1;` | `6 W multiple unsequenced modifications to 'i' [-Wunsequenced]` |
| `p[i] = i++;` | `9 W unsequenced modification and access to 'i' [-Wunsequenced]` |
| `f1(i = 1) + f1(i = 2);` | `11 W expression result unused [-Wunused-value]`<br>`6 W multiple unsequenced modifications to 'i' [-Wunsequenced]` |
| `i = (i = 1) + 1;` | `8 W multiple unsequenced modifications to 'i' [-Wunsequenced]` |
| `(i++, i++);` | — |
| `i++ && i++;` | — |
| `i++ ? i++ : 0;` | — |
| `j = i++ + (i ? 1 : 2);` | `6 W unsequenced modification and access to 'i' [-Wunsequenced]` |
| `int a = 1; a = a++;` | `17 W multiple unsequenced modifications to 'a' [-Wunsequenced]` |
| `s.a = s.a++;` | — |
| `ps->a = ps->a++;` | — |
| `arr[0] = arr[0]++;` | — |
| `vi = vi++;` | `8 W multiple unsequenced modifications to 'vi' [-Wunsequenced]` |
| `int x = x++;` | — |
| `f1((i++, i++));` | — |
| `i = f1(i++);` | — |
| `i += i++;` | `7 W unsequenced modification and access to 'i' [-Wunsequenced]` |
| `sizeof(i++ + i++);` | `7 W expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]`<br>`1 W expression result unused [-Wunused-value]` |
| `i == i++;` | `3 W equality comparison result unused [-Wunused-comparison]`<br>`3 N use '=' to turn this equality comparison into an assignment`<br>`7 W unsequenced modification and access to 'i' [-Wunsequenced]` |
| `*p++ = *p++;` | `3 W multiple unsequenced modifications to 'p' [-Wunsequenced]` |
| `if (i = i++) { }` | `7 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`7 N place parentheses around the assignment to silence this warning`<br>`7 N use '==' to turn this assignment into an equality comparison`<br>`10 W multiple unsequenced modifications to 'i' [-Wunsequenced]` |
| `for (; i = i++; ) ;` | `10 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`10 N place parentheses around the assignment to silence this warning`<br>`10 N use '==' to turn this assignment into an equality comparison`<br>`13 W multiple unsequenced modifications to 'i' [-Wunsequenced]` |
| `(void)(i++ + i++);` | `9 W multiple unsequenced modifications to 'i' [-Wunsequenced]` |
| `k = (i++ + 1, i);` | `10 W left operand of comma operator has no effect [-Wunused-value]` |
| `static int x = 1 << 33;` | `18 W shift count >= width of type [-Wshift-count-overflow]` |
| `int x = -1 >> 1;` | — |
| `int x = 1 << 33;` | `11 W shift count >= width of type [-Wshift-count-overflow]` |
| `i = 1u << 32;` | `8 W shift count >= width of type [-Wshift-count-overflow]` |
| `c <<= 9;` | `3 W shift count >= width of type [-Wshift-count-overflow]` |
| `c = c << 9;` | — |
| `l = 1 << 40;` | `7 W shift count >= width of type [-Wshift-count-overflow]` |
| `l = 1l << 40;` | — |
| `l = 1l << 64;` | `8 W shift count >= width of type [-Wshift-count-overflow]` |
| `i = i << 32 >> 1;` | `7 W shift count >= width of type [-Wshift-count-overflow]` |
| `i = arr[ci + 5];` | `5 W array index 6 is past the end of the array (that has type 'int[3]') [-Warray-bounds]`<br>`prelude N array 'arr' declared here` |
| `i = "abc"[5];` | `5 W array index 5 is past the end of the array (that has type 'char[4]') [-Warray-bounds]` |
| `i = "abc"[4];` | `5 W array index 4 is past the end of the array (that has type 'char[4]') [-Warray-bounds]` |
| `i = s.a[3];` | `8 E subscripted value is not an array, pointer, or vector` |
| `int m2[2][3]; i = m2[2][0];` | `19 W array index 2 is past the end of the array (that has type 'int[2][3]') [-Warray-bounds]`<br>`1 N array 'm2' declared here` |
| `int m2[2][3]; i = m2[1][3];` | `19 W array index 3 is past the end of the array (that has type 'int[3]') [-Warray-bounds]`<br>`1 N array 'm2' declared here` |
| `struct { int a[2]; } t; i = t.a[2];` | — |
| `struct { int n; int a[1]; } t; i = t.a[2];` | — |
| `struct { int n; int a[2]; } *q; i = q->a[2];` | — |
| `struct { int n; int a[]; } *q; i = q->a[2];` | — |
| `struct { int a[2]; int n; } *q; i = q->a[2];` | `37 W array index 2 is past the end of the array (that has type 'int[2]') [-Warray-bounds]`<br>`10 N array 'a' declared here` |
| `int x[2]; i = *(x + 2);` | — |
| `int x[2]; p = &x[2];` | — |
| `int x[2]; p = &x[3];` | `16 W array index 3 is past the end of the array (that has type 'int[2]') [-Warray-bounds]`<br>`1 N array 'x' declared here` |
| `int x[2]; for (i = 0; i < 2; i++) x[2] = 1;` | `35 W array index 2 is past the end of the array (that has type 'int[2]') [-Warray-bounds]`<br>`1 N array 'x' declared here` |
| `int x[2]; x[2]++;` | `11 W array index 2 is past the end of the array (that has type 'int[2]') [-Warray-bounds]`<br>`1 N array 'x' declared here` |
| `int x[2]; sizeof x[5];` | `11 W expression result unused [-Wunused-value]` |
| `int x[2]; (void)sizeof(x[5]);` | — |
| `int x[2]; i = i ? x[2] : 0;` | `19 W array index 2 is past the end of the array (that has type 'int[2]') [-Warray-bounds]`<br>`1 N array 'x' declared here` |
| `int x[2]; i = 0 ? x[2] : 0;` | — |
| `int x[2]; if (0) x[2] = 1;` | — |
| `char x[2]; i = ((int *)x)[1];` | — |
| `int f2(int a[2]); f2((int[1]){ 0 });` | — |
| `i = 0 / 0;` | `7 W division by zero is undefined [-Wdivision-by-zero]` |
| `d = 1.0 / 0;` | — |
| `d = 1.0 / 0.0;` | — |
| `i = 1 % 0;` | `7 W remainder by zero is undefined [-Wdivision-by-zero]` |
| `i = i / (1 - 1);` | `7 W division by zero is undefined [-Wdivision-by-zero]` |
| `i = i / 0u;` | `7 W division by zero is undefined [-Wdivision-by-zero]` |
| `i = i / (int)0.0;` | `7 W division by zero is undefined [-Wdivision-by-zero]` |
| `i /= 1 / 0;` | `8 W division by zero is undefined [-Wdivision-by-zero]` |
| `i = p == 0 ? 1 : 0;` | — |
| `while (p = cp) { }` | `10 X incompatible pointer types assigning to 'int *' from 'char *' [-Wincompatible-pointer-types]`<br>`10 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`10 N place parentheses around the assignment to silence this warning`<br>`10 N use '==' to turn this assignment into an equality comparison` |
| `if (f0) { }` | `5 W address of function 'f0' will always evaluate to 'true' [-Wpointer-bool-conversion]`<br>`5 N prefix with the address-of operator to silence this warning` |
| `if (f0 == 0) { }` | `5 W comparison of function 'f0' equal to a null pointer is always false [-Wtautological-pointer-compare]`<br>`5 N prefix with the address-of operator to silence this warning`<br>`5 N suffix with parentheses to turn this into a function call` |
| `if (f0()) ;;` | `11 W if statement has empty body [-Wempty-body]`<br>`11 N put the semicolon on a separate line to silence this warning` |
| `f0 == 1;` | `4 X comparison between pointer and integer ('int (*)(void)' and 'int') [-Wpointer-integer-compare]`<br>`4 W equality comparison result unused [-Wunused-comparison]` |
| `if (&s.a) { }` | `8 W address of 's.a' will always evaluate to 'true' [-Wpointer-bool-conversion]` |
| `if (&ps->a) { }` | `10 W address of 'ps->a' will always evaluate to 'true' [-Wpointer-bool-conversion]` |
| `if (&arr[0]) { }` | — |
| `if (arr == 0) { }` | `5 W comparison of array 'arr' equal to a null pointer is always false [-Wtautological-pointer-compare]` |
| `if (ps->a = 1) { }` | `11 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`11 N place parentheses around the assignment to silence this warning`<br>`11 N use '==' to turn this assignment into an equality comparison` |
| `if (!&i) { }` | `7 W address of 'i' will always evaluate to 'true' [-Wpointer-bool-conversion]` |
| `i = &i == p;` | — |
| `k = !arr;` | `6 W address of array 'arr' will always evaluate to 'true' [-Wpointer-bool-conversion]` |
| `arr ? 1 : 2;` | `1 W address of array 'arr' will always evaluate to 'true' [-Wpointer-bool-conversion]`<br>`11 W expression result unused [-Wunused-value]` |
| `while (1) { }` | — |
| `while (i, 1) { }` | `8 W left operand of comma operator has no effect [-Wunused-value]` |
| `if ("abc") { }` | — |
| `if (!"abc") { }` | — |
| `if ("abc" == 0) { }` | — |
| `i = __func__ == 0;` | — |
| `if (EA) { }` | — |
| `if (e == 5) { }` | — |
| `if (e = 5) { }` | `7 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`7 N place parentheses around the assignment to silence this warning`<br>`7 N use '==' to turn this assignment into an equality comparison` |
| `__builtin_expect(!!(i = j), 1);` | `1 W ignoring return value of function declared with const attribute [-Wunused-value]` |
| `int unused_var;` | — |
| `static int unused_static;` | — |
| `int x; i = x;` | — |
| `return; i = 1;` | — |
| `for (;;) { } i = 1;` | — |

#### `7-order`: the order in a body

Added to the prelude:

```c
int wur2(void);
```

| input | Clang 18 |
|---|---|
| `i << 40; i == 1;` | `12 W equality comparison result unused [-Wunused-comparison]`<br>`12 N use '=' to turn this equality comparison into an assignment`<br>`3 W shift count >= width of type [-Wshift-count-overflow]`<br>`3 W expression result unused [-Wunused-value]` |
| `i = i << 40; i = nope;` | `18 E use of undeclared identifier 'nope'`<br>`7 W shift count >= width of type [-Wshift-count-overflow]` |
| `i; f1(i++ + i++); i == 1; j;` | `21 W equality comparison result unused [-Wunused-comparison]`<br>`21 N use '=' to turn this equality comparison into an assignment`<br>`1 W expression result unused [-Wunused-value]`<br>`8 W multiple unsequenced modifications to 'i' [-Wunsequenced]`<br>`27 W expression result unused [-Wunused-value]` |
| `i = 1 / 0; int x[-1]; i;` | `18 E 'x' declared as an array with a negative size`<br>`7 W division by zero is undefined [-Wdivision-by-zero]`<br>`23 W expression result unused [-Wunused-value]` |
| `if (i) ; i; if (j) ;` | `8 W if statement has empty body [-Wempty-body]`<br>`8 N put the semicolon on a separate line to silence this warning`<br>`20 W if statement has empty body [-Wempty-body]`<br>`20 N put the semicolon on a separate line to silence this warning`<br>`10 W expression result unused [-Wunused-value]` |
| `{ i; } wur2(); j;` | `3 W expression result unused [-Wunused-value]`<br>`16 W expression result unused [-Wunused-value]` |
| `int x = 5000000000; i == 2; c = 300;` | `23 W equality comparison result unused [-Wunused-comparison]`<br>`23 N use '=' to turn this equality comparison into an assignment`<br>`9 W implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704 [-Wconstant-conversion]`<br>`33 W implicit conversion from 'int' to 'char' changes value from 300 to 44 [-Wconstant-conversion]` |
| `return 1; i = i << 40;` | `1 D void function 'f' should not return a value [-Wreturn-type]`<br>`17 W shift count >= width of type [-Wshift-count-overflow]` |
| `i = 1 / 0; goto L;` | `17 E use of undeclared label 'L'`<br>`7 W division by zero is undefined [-Wdivision-by-zero]` |
| `i; L: ; L: ;` | `9 E redefinition of label 'L'`<br>`4 N previous definition is here`<br>`1 W expression result unused [-Wunused-value]` |
| `switch (i) { case 0x100000000: ; } i = i << 40; switch (e) { }` | `19 W overflow converting case value to switch condition type (4294967296 to 0) [-Wswitch]`<br>`57 W enumeration values 'EA', 'EB', and 'EC' not handled in switch [-Wswitch]`<br>`42 W shift count >= width of type [-Wshift-count-overflow]` |
| `while (i) ; i; { }` | `11 W while loop has empty body [-Wempty-body]`<br>`11 N put the semicolon on a separate line to silence this warning`<br>`13 W expression result unused [-Wunused-value]` |

#### `7-order2`: the order in a file

The input is the whole file.

| input | Clang 18 |
|---|---|
| `int i, bad[nope]; void f(void) { i << 40; i == 1; }` | `12 E use of undeclared identifier 'nope'`<br>`45 W equality comparison result unused [-Wunused-comparison]`<br>`45 N use '=' to turn this equality comparison into an assignment`<br>`36 W shift count >= width of type [-Wshift-count-overflow]`<br>`36 W expression result unused [-Wunused-value]` |
| `int i; int f(void) { i << 40; }` | `24 W shift count >= width of type [-Wshift-count-overflow]`<br>`24 W expression result unused [-Wunused-value]`<br>`31 W non-void function does not return a value [-Wreturn-type]` |
| `int i; int f(void) { goto L; i << 40; }` | `27 E use of undeclared label 'L'`<br>`32 W shift count >= width of type [-Wshift-count-overflow]`<br>`32 W expression result unused [-Wunused-value]` |
| `int f(int n) { n << 40; goto L; int x[n]; L: ; }` | `25 E cannot jump from this goto statement to its label`<br>`37 N jump bypasses initialization of variable length array`<br>`18 W shift count >= width of type [-Wshift-count-overflow]`<br>`18 W expression result unused [-Wunused-value]` |
| `int i; void f(void) { i << 40; } int bad[nope];` | `25 W shift count >= width of type [-Wshift-count-overflow]`<br>`25 W expression result unused [-Wunused-value]`<br>`42 E use of undeclared identifier 'nope'` |
| `int i; void f(void) { i << 40; i = nope; }` | `36 E use of undeclared identifier 'nope'`<br>`25 W shift count >= width of type [-Wshift-count-overflow]`<br>`25 W expression result unused [-Wunused-value]` |
| `int i; void f(void) { ({ i << 40; }); i == 1; }` | `24 P use of GNU statement expression extension [-Wgnu-statement-expression]`<br>`41 W equality comparison result unused [-Wunused-comparison]`<br>`41 N use '=' to turn this equality comparison into an assignment`<br>`28 W shift count >= width of type [-Wshift-count-overflow]`<br>`28 W expression result unused [-Wunused-value]` |
| `int f(int a) { if (a) ; a; }` | `23 W if statement has empty body [-Wempty-body]`<br>`23 N put the semicolon on a separate line to silence this warning`<br>`25 W expression result unused [-Wunused-value]`<br>`28 W non-void function does not return a value [-Wreturn-type]` |
| `int f(void) { int x; return &x; }` | `29 D incompatible pointer to integer conversion returning 'int *' from a function with result type 'int'; remove & [-Wint-conversion]`<br>`30 W address of stack memory associated with local variable 'x' returned [-Wreturn-stack-address]` |
| `static int g(void); int f(void) { g(); 1; }` | `40 W expression result unused [-Wunused-value]`<br>`43 W non-void function does not return a value [-Wreturn-type]`<br>`12 W function 'g' has internal linkage but is not defined [-Wundefined-internal]`<br>`35 N used here` |
| `int g(int a) { a; } int f(int a) { a; }` | `16 W expression result unused [-Wunused-value]`<br>`19 W non-void function does not return a value [-Wreturn-type]`<br>`36 W expression result unused [-Wunused-value]`<br>`39 W non-void function does not return a value [-Wreturn-type]` |
| `int f(a) { a; }` | `7 D parameter 'a' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int [-Wimplicit-int]`<br>`5 W a function definition without a prototype is deprecated in all versions of C and is not supported in C23 [-Wdeprecated-non-prototype]`<br>`12 W expression result unused [-Wunused-value]` |

#### `7-paren`: conditions and parentheses

Prelude as `7-unused`.

| input | Clang 18 |
|---|---|
| `if (i = 1) ;;` | `7 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`7 N place parentheses around the assignment to silence this warning`<br>`7 N use '==' to turn this assignment into an equality comparison`<br>`12 W if statement has empty body [-Wempty-body]`<br>`12 N put the semicolon on a separate line to silence this warning` |
| `if (i = j) { }` | `7 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`7 N place parentheses around the assignment to silence this warning`<br>`7 N use '==' to turn this assignment into an equality comparison` |
| `if ((i = j)) { }` | — |
| `while (i = j) { }` | `10 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`10 N place parentheses around the assignment to silence this warning`<br>`10 N use '==' to turn this assignment into an equality comparison` |
| `do ; while (i = j);` | `15 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`15 N place parentheses around the assignment to silence this warning`<br>`15 N use '==' to turn this assignment into an equality comparison` |
| `for (; i = j; ) { }` | `10 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`10 N place parentheses around the assignment to silence this warning`<br>`10 N use '==' to turn this assignment into an equality comparison` |
| `switch (i = j) { }` | — |
| `i = j = k;` | — |
| `if (!(i = j)) { }` | — |
| `if (i = j && k) { }` | `7 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`7 N place parentheses around the assignment to silence this warning`<br>`7 N use '==' to turn this assignment into an equality comparison` |
| `if ((i = j) && k) { }` | — |
| `i = (j = k);` | — |
| `if (i == j) { }` | — |
| `if ((i == j)) { }` | `8 W equality comparison with extraneous parentheses [-Wparentheses-equality]`<br>`8 N remove extraneous parentheses around the comparison to silence this warning`<br>`8 N use '=' to turn this equality comparison into an assignment` |
| `if (((i == j))) { }` | `9 W equality comparison with extraneous parentheses [-Wparentheses-equality]`<br>`9 N remove extraneous parentheses around the comparison to silence this warning`<br>`9 N use '=' to turn this equality comparison into an assignment` |
| `while ((i == j)) { }` | `11 W equality comparison with extraneous parentheses [-Wparentheses-equality]`<br>`11 N remove extraneous parentheses around the comparison to silence this warning`<br>`11 N use '=' to turn this equality comparison into an assignment` |
| `for (; (i == j); ) { }` | `11 W equality comparison with extraneous parentheses [-Wparentheses-equality]`<br>`11 N remove extraneous parentheses around the comparison to silence this warning`<br>`11 N use '=' to turn this equality comparison into an assignment` |
| `do ; while ((i == j));` | `16 W equality comparison with extraneous parentheses [-Wparentheses-equality]`<br>`16 N remove extraneous parentheses around the comparison to silence this warning`<br>`16 N use '=' to turn this equality comparison into an assignment` |
| `if ((i != j)) { }` | — |
| `if ((i < j)) { }` | — |
| `if ((1 == i)) { }` | — |
| `if ((i == 1) && j) { }` | — |
| `if ((ps->a == 1)) { }` | `12 W equality comparison with extraneous parentheses [-Wparentheses-equality]`<br>`12 N remove extraneous parentheses around the comparison to silence this warning`<br>`12 N use '=' to turn this equality comparison into an assignment` |
| `if ((f0() == 1)) { }` | — |
| `if ((arr[0] == 1)) { }` | `13 W equality comparison with extraneous parentheses [-Wparentheses-equality]`<br>`13 N remove extraneous parentheses around the comparison to silence this warning`<br>`13 N use '=' to turn this equality comparison into an assignment` |
| `if ((*p == 1)) { }` | `9 W equality comparison with extraneous parentheses [-Wparentheses-equality]`<br>`9 N remove extraneous parentheses around the comparison to silence this warning`<br>`9 N use '=' to turn this equality comparison into an assignment` |
| `(i = j) ? 1 : 2;` | `15 W expression result unused [-Wunused-value]` |
| `i = j ? 1 : 2;` | — |
| `int x = (i = j) ? 1 : 2;` | — |
| `i = j = 1 ? 2 : 3;` | — |
| `k = i = j ? 1 : 2;` | — |
| `if (i += 1) { }` | — |
| `if (i \|= 1) { }` | `7 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`7 N place parentheses around the assignment to silence this warning`<br>`7 N use '!=' to turn this compound assignment into an inequality comparison` |
| `if (b = 1) { }` | `7 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`7 N place parentheses around the assignment to silence this warning`<br>`7 N use '==' to turn this assignment into an equality comparison` |
| `if (s = s2) { }` | `7 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`7 N place parentheses around the assignment to silence this warning`<br>`7 N use '==' to turn this assignment into an equality comparison`<br>`1 E statement requires expression of scalar type ('struct S' invalid)` |
| `return (i == j);` | `1 D void function 'f' should not return a value [-Wreturn-type]` |
| `if (i & 1 == 0) { }` | `7 W & has lower precedence than ==; == will be evaluated first [-Wparentheses]`<br>`7 N place parentheses around the '==' expression to silence this warning`<br>`7 N place parentheses around the & expression to evaluate it first` |
| `if (i && j \|\| k) { }` | — |
| `if (p = 0) { }` | `7 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`7 N place parentheses around the assignment to silence this warning`<br>`7 N use '==' to turn this assignment into an equality comparison` |
| `if (i = 1, j) { }` | — |
| `if (j, i = 1) { }` | `5 W left operand of comma operator has no effect [-Wunused-value]` |
| `while ((i == j), 1) { }` | `11 W left operand of comma operator has no effect [-Wunused-value]` |
| `switch ((i == j)) { }` | `1 W switch condition has boolean value [-Wswitch-bool]` |
| `if ((EA == e)) { }` | — |
| `if ((ci == 1)) { }` | — |
| `k = (i = j) ? 1 : 2;` | — |
| `k = !i = j;` | `8 E expression is not assignable` |
| `if (__extension__ (i = j)) { }` | — |
| `if (!i == j) { }` | `5 W logical not is only applied to the left hand side of this comparison [-Wlogical-not-parentheses]`<br>`5 N add parentheses after the '!' to evaluate the comparison first`<br>`5 N add parentheses around left hand side expression to silence this warning` |
| `if (__builtin_expect(i = 1, 0)) { }` | — |
| `k = i = 1 \|\| j;` | — |
| `if (d = 1) { }` | `7 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`7 N place parentheses around the assignment to silence this warning`<br>`7 N use '==' to turn this assignment into an equality comparison` |
| `if (ai = 1) { }` | `8 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`8 N place parentheses around the assignment to silence this warning`<br>`8 N use '==' to turn this assignment into an equality comparison` |

#### `7-reach`: what waits

Added to the prelude:

```c
__attribute__((warn_unused_result)) int wur(void); __attribute__((pure)) int pu(int); struct BF {
int m : 3; unsigned n : 1; } bf; __attribute__((nonnull)) void nn(int *); void *memset(void *,
int, unsigned long); unsigned long strlen(const char *); int g2(int, int); int abs(int);
```

| input | reached | after `return;` | after `return;`, an error in the file | |
|---|---|---|---|---|
| `i = i << 40;` | `7 W shift count >= width of type [-Wshift-count-overflow]` | — | the same | withheld |
| `i = i << -1;` | `7 W shift count is negative [-Wshift-count-negative]` | — | the same | withheld |
| `i = i >> 32;` | `7 W shift count >= width of type [-Wshift-count-overflow]` | — | the same | withheld |
| `i = -1 << 1;` | `8 W shifting a negative signed value is undefined [-Wshift-negative-value]` | — | the same | withheld |
| `i = 1 << 31;` | — | — | — | none |
| `i = 3 << 31;` | `7 W signed shift result (0x180000000) requires 34 bits to represent, but 'int' only has 32 bits [-Wshift-overflow]` | the same | the same | always given |
| `i = i / 0;` | `7 W division by zero is undefined [-Wdivision-by-zero]` | — | the same | withheld |
| `i = i % 0;` | `7 W remainder by zero is undefined [-Wdivision-by-zero]` | — | the same | withheld |
| `i /= 0;` | `3 W division by zero is undefined [-Wdivision-by-zero]` | — | the same | withheld |
| `i %= 0;` | `3 W remainder by zero is undefined [-Wdivision-by-zero]` | — | the same | withheld |
| `i <<= 40;` | `3 W shift count >= width of type [-Wshift-count-overflow]` | — | the same | withheld |
| `d = d / 0;` | — | — | — | none |
| `i = arr[5];` | `5 W array index 5 is past the end of the array (that has type 'int[3]') [-Warray-bounds]` | — | the same | withheld |
| `i = arr[-1];` | `5 W array index -1 is before the beginning of the array [-Warray-bounds]` | — | the same | withheld |
| `i = *(arr + 5);` | — | — | — | none |
| `p = &arr[3];` | — | — | — | none |
| `p = &arr[4];` | `6 W array index 4 is past the end of the array (that has type 'int[3]') [-Warray-bounds]` | — | the same | withheld |
| `p = arr + 4;` | — | — | — | none |
| `arr[3] = 1;` | `1 W array index 3 is past the end of the array (that has type 'int[3]') [-Warray-bounds]` | — | the same | withheld |
| `i = 5000000000;` | `5 W implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704 [-Wconstant-conversion]` | — | the same | withheld |
| `c = 300;` | `5 W implicit conversion from 'int' to 'char' changes value from 300 to 44 [-Wconstant-conversion]` | — | the same | withheld |
| `i = 1.5;` | `5 W implicit conversion from 'double' to 'int' changes value from 1.5 to 1 [-Wliteral-conversion]` | the same | the same | always given |
| `c = i ? 300 : 1;` | `9 W implicit conversion from 'int' to 'char' changes value from 300 to 44 [-Wconstant-conversion]` | — | the same | withheld |
| `bf.m = 9;` | `6 W implicit truncation from 'int' to bit-field changes value from 9 to 1 [-Wbitfield-constant-conversion]` | the same | the same | always given |
| `bf.n = 2;` | `6 W implicit truncation from 'int' to bit-field changes value from 2 to 0 [-Wbitfield-constant-conversion]` | the same | the same | always given |
| `int x = 5000000000;` | `9 W implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704 [-Wconstant-conversion]` | — | the same | withheld |
| `char x = 300;` | `10 W implicit conversion from 'int' to 'char' changes value from 300 to 44 [-Wconstant-conversion]` | — | the same | withheld |
| `b = 0.5;` | `5 W implicit conversion from 'double' to '_Bool' changes value from 0.5 to true [-Wliteral-conversion]` | the same | the same | always given |
| `f1(5000000000);` | `4 W implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704 [-Wconstant-conversion]` | — | the same | withheld |
| `i = 2147483647 + 1;` | `16 W overflow in expression; result is -2147483648 with type 'int' [-Winteger-overflow]` | the same | the same | always given |
| `l = 65536 * 65536;` | `11 W overflow in expression; result is 0 with type 'int' [-Winteger-overflow]` | the same | the same | always given |
| `i = 1 / 0;` | `7 W division by zero is undefined [-Wdivision-by-zero]` | — | the same | withheld |
| `i;` | `1 W expression result unused [-Wunused-value]` | — | the same | withheld |
| `i == 1;` | `3 W equality comparison result unused [-Wunused-comparison]`<br>`3 N use '=' to turn this equality comparison into an assignment` | the same | the same | always given |
| `i, f0();` | `1 W left operand of comma operator has no effect [-Wunused-value]` | — | the same | withheld |
| `wur();` | `1 W ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]` | the same | the same | always given |
| `pu(1);` | `1 W ignoring return value of function declared with pure attribute [-Wunused-value]` | the same | the same | always given |
| `if (i = j) { }` | `7 W using the result of an assignment as a condition without parentheses [-Wparentheses]`<br>`7 N place parentheses around the assignment to silence this warning`<br>`7 N use '==' to turn this assignment into an equality comparison` | the same | the same | always given |
| `if ((i == j)) { }` | `8 W equality comparison with extraneous parentheses [-Wparentheses-equality]`<br>`8 N remove extraneous parentheses around the comparison to silence this warning`<br>`8 N use '=' to turn this equality comparison into an assignment` | the same | the same | always given |
| `k = i == i;` | `7 W self-comparison always evaluates to true [-Wtautological-compare]` | the same | the same | always given |
| `k = &i == 0;` | `6 W comparison of address of 'i' equal to a null pointer is always false [-Wtautological-pointer-compare]` | the same | the same | always given |
| `if (&i) { }` | `6 W address of 'i' will always evaluate to 'true' [-Wpointer-bool-conversion]` | the same | the same | always given |
| `b = &i;` | `6 W address of 'i' will always evaluate to 'true' [-Wpointer-bool-conversion]` | the same | the same | always given |
| `if (arr) { }` | `5 W address of array 'arr' will always evaluate to 'true' [-Wpointer-bool-conversion]` | the same | the same | always given |
| `k = u < 0;` | — | — | — | none |
| `k = u >= 0;` | — | — | — | none |
| `k = c == 300;` | `7 W result of comparison of constant 300 with expression of type 'char' is always false [-Wtautological-constant-out-of-range-compare]` | — | the same | withheld |
| `k = (unsigned char)c > 255;` | — | — | — | none |
| `i = i++;` | `6 W multiple unsequenced modifications to 'i' [-Wunsequenced]` | — | the same | withheld |
| `i = i++ + i;` | `6 W unsequenced modification and access to 'i' [-Wunsequenced]` | — | the same | withheld |
| `i = ++i + 1;` | `5 W multiple unsequenced modifications to 'i' [-Wunsequenced]` | — | the same | withheld |
| `k = i + i++;` | `10 W unsequenced modification and access to 'i' [-Wunsequenced]` | — | the same | withheld |
| `i = i++, j;` | `10 W expression result unused [-Wunused-value]`<br>`6 W multiple unsequenced modifications to 'i' [-Wunsequenced]` | — | the same | withheld |
| `g2(i++, i);` | `5 W unsequenced modification and access to 'i' [-Wunsequenced]` | — | the same | withheld |
| `arr[i] = i++;` | `11 W unsequenced modification and access to 'i' [-Wunsequenced]` | — | the same | withheld |
| `*(int *)0;` | `1 W indirection of non-volatile null pointer will be deleted, not trap [-Wnull-dereference]`<br>`1 N consider using __builtin_trap() or qualifying pointer with 'volatile'`<br>`1 W expression result unused [-Wunused-value]` | — | the same | withheld |
| `*(int *)0 = 1;` | `1 W indirection of non-volatile null pointer will be deleted, not trap [-Wnull-dereference]`<br>`1 N consider using __builtin_trap() or qualifying pointer with 'volatile'` | — | the same | withheld |
| `i = *(int *)0;` | `5 W indirection of non-volatile null pointer will be deleted, not trap [-Wnull-dereference]`<br>`5 N consider using __builtin_trap() or qualifying pointer with 'volatile'` | — | the same | withheld |
| `i = *(volatile int *)0;` | — | — | — | none |
| `((struct S *)0)->a = 1;` | — | — | — | none |
| `nn(0);` | `5 W null passed to a callee that requires a non-null argument [-Wnonnull]` | — | the same | withheld |
| `nn((void *)0);` | `13 W null passed to a callee that requires a non-null argument [-Wnonnull]` | — | the same | withheld |
| `cp = "abc" + i;` | `12 W adding 'int' to a string does not append to the string [-Wstring-plus-int]`<br>`12 N use array indexing to silence this warning` | the same | the same | always given |
| `cp = "abc" + 1;` | `12 W adding 'int' to a string does not append to the string [-Wstring-plus-int]`<br>`12 N use array indexing to silence this warning` | the same | the same | always given |
| `cp = cp + 'a';` | `9 W adding 'char' to a string pointer does not append to the string [-Wstring-plus-char]`<br>`9 N use array indexing to silence this warning` | the same | the same | always given |
| `cp = "abc" + 'a';` | `12 W adding 'int' to a string does not append to the string [-Wstring-plus-int]`<br>`12 N use array indexing to silence this warning`<br>`12 W adding 'char' to a string pointer does not append to the string [-Wstring-plus-char]`<br>`12 N use array indexing to silence this warning` | the same | the same | always given |
| `if (i && 5) { }` | `7 W use of logical '&&' with constant operand [-Wconstant-logical-operand]`<br>`7 N use '&' for a bitwise operation`<br>`7 N remove constant to silence this warning` | the same | the same | always given |
| `if (i \|\| 4) { }` | `7 W use of logical '||' with constant operand [-Wconstant-logical-operand]`<br>`7 N use '|' for a bitwise operation` | the same | the same | always given |
| `k = i ^ 2;` | — | — | — | none |
| `k = 2 ^ 8;` | `7 W result of '2 ^ 8' is 10; did you mean '1 << 8' (256)? [-Wxor-used-as-pow]`<br>`7 N replace expression with '0x2 ^ 8' to silence this warning` | the same | the same | always given |
| `k = 10 ^ 3;` | `8 W result of '10 ^ 3' is 9; did you mean '1e3'? [-Wxor-used-as-pow]`<br>`8 N replace expression with '0xA ^ 3' to silence this warning` | the same | the same | always given |
| `if (!i == j) { }` | `5 W logical not is only applied to the left hand side of this comparison [-Wlogical-not-parentheses]`<br>`5 N add parentheses after the '!' to evaluate the comparison first`<br>`5 N add parentheses around left hand side expression to silence this warning` | the same | the same | always given |
| `k = !i & j;` | `5 W logical not is only applied to the left hand side of this bitwise operator [-Wlogical-not-parentheses]`<br>`5 N add parentheses after the '!' to evaluate the bitwise operator first`<br>`5 N add parentheses around left hand side expression to silence this warning` | the same | the same | always given |
| `k = i & j == 0;` | `7 W & has lower precedence than ==; == will be evaluated first [-Wparentheses]`<br>`7 N place parentheses around the '==' expression to silence this warning`<br>`7 N place parentheses around the & expression to evaluate it first` | the same | the same | always given |
| `k = i << 1 + 1;` | `12 W operator '<<' has lower precedence than '+'; '+' will be evaluated first [-Wshift-op-parentheses]`<br>`12 N place parentheses around the '+' expression to silence this warning` | the same | the same | always given |
| `k = i + j ? 1 : 2;` | — | — | — | none |
| `if (i) ;` | `8 W if statement has empty body [-Wempty-body]`<br>`8 N put the semicolon on a separate line to silence this warning` | the same | the same | always given |
| `switch (i == 1) { case 1: ; }` | `1 W switch condition has boolean value [-Wswitch-bool]` | the same | the same | always given |
| `switch (i) { case 0x100000000: ; }` | `19 W overflow converting case value to switch condition type (4294967296 to 0) [-Wswitch]` | the same | the same | always given |
| `switch (e) { case EA: ; }` | `9 W enumeration values 'EB' and 'EC' not handled in switch [-Wswitch]` | the same | the same | always given |
| `switch (e) { case EA: case EB: case EC: case 9: ; }` | `46 W case value not in enumerated type 'enum E' [-Wswitch]` | the same | the same | always given |
| `switch (1) { case 2: ; }` | `9 W no case matching constant switch condition '1'` | the same | the same | always given |
| `p = i;` | `3 D incompatible integer to pointer conversion assigning to 'int *' from 'int'; take the address with & [-Wint-conversion]` | the same | the same | always given |
| `p = 5;` | `3 D incompatible integer to pointer conversion assigning to 'int *' from 'int' [-Wint-conversion]` | the same | the same | always given |
| `p = cp;` | `3 X incompatible pointer types assigning to 'int *' from 'char *' [-Wincompatible-pointer-types]` | the same | the same | always given |
| `int *q = &ci;` | `6 X initializing 'int *' with an expression of type 'const int *' discards qualifiers [-Wincompatible-pointer-types-discards-qualifiers]` | the same | the same | always given |
| `i = p;` | `3 D incompatible pointer to integer conversion assigning to 'int' from 'int *'; dereference with * [-Wint-conversion]` | the same | the same | always given |
| `p = (int *)i;` | `5 W cast to 'int *' from smaller integer type 'int' [-Wint-to-pointer-cast]` | the same | the same | always given |
| `c = (char)p;` | `5 W cast to smaller integer type 'char' from 'int *' [-Wpointer-to-int-cast]` | the same | the same | always given |
| `i = sizeof(arr) / sizeof(p);` | `17 W expression does not compute the number of elements in this array; element type is 'int', not 'int *' [-Wsizeof-array-div]`<br>`17 N place parentheses around the 'sizeof (p)' expression to silence this warning` | the same | the same | always given |
| `int g(int a[3]); g((int[2]){1, 2});` | — | — | — | none |
| `void g(int a[static 3]); g((int[2]){1, 2});` | `26 W array argument is too small; contains 2 elements, callee requires at least 3 [-Warray-bounds]`<br>`12 N callee declares array parameter as static here` | the same | the same | always given |
| `void g(int a[static 3]); g(0);` | `26 W null passed to a callee that requires a non-null argument [-Wnonnull]`<br>`12 N callee declares array parameter as static here` | the same | the same | always given |
| `k = f0 == 0;` | `5 W comparison of function 'f0' equal to a null pointer is always false [-Wtautological-pointer-compare]`<br>`5 N prefix with the address-of operator to silence this warning`<br>`5 N suffix with parentheses to turn this into a function call` | the same | the same | always given |
| `k = p == j;` | `7 X comparison between pointer and integer ('int *' and 'int') [-Wpointer-integer-compare]` | the same | the same | always given |
| `k = p == cp;` | `7 X comparison of distinct pointer types ('int *' and 'char *') [-Wcompare-distinct-pointer-types]` | the same | the same | always given |
| `k = p < 0;` | `7 P ordered comparison between pointer and zero ('int *' and 'int') is an extension [-Wpedantic]` | the same | the same | always given |
| `k = 1 < i < 3;` | `11 W result of comparison of constant 3 with boolean expression is always true [-Wtautological-constant-out-of-range-compare]` | — | the same | withheld |
| `k = i == 1.5;` | — | — | — | none |
| `fl = 1e300;` | — | — | — | none |
| `fl = 16777217;` | `6 W implicit conversion from 'int' to 'float' changes value from 16777217 to 16777216 [-Wimplicit-const-int-float-conversion]` | — | the same | withheld |
| `k = d == 1;` | — | — | — | none |
| `e = 9;` | — | — | — | none |
| `b = 2;` | — | — | — | none |
| `vi = 5000000000;` | `6 W implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704 [-Wconstant-conversion]` | — | the same | withheld |
| `i = (char)300;` | — | — | — | none |
| `u = -1;` | — | — | — | none |
| `k = sizeof(i == 1);` | — | — | — | none |
| `k = sizeof(i++);` | `11 W expression with side effects has no effect in an unevaluated context [-Wunevaluated-expression]` | the same | the same | always given |
| `k = "a" == cp;` | `9 W result of comparison against a string literal is unspecified (use an explicit string comparison function instead) [-Wstring-compare]` | the same | the same | always given |
| `k = "a" == "a";` | `9 W result of comparison against a string literal is unspecified (use an explicit string comparison function instead) [-Wstring-compare]` | the same | the same | always given |
| `k = -i < 0;` | — | — | — | none |
| `i = (int)1e300;` | — | — | — | none |
| `i = 1e300;` | `5 W implicit conversion of out of range value from 'double' to 'int' is undefined [-Wliteral-conversion]` | the same | the same | always given |
| `i = 08;` | `6 E invalid digit '8' in octal constant` | the same | the same | always given |
| `i = __builtin_abs(l);` | `5 W absolute value function '__builtin_abs' given an argument of type 'long' but has parameter of type 'int' which may cause truncation of value [-Wabsolute-value]`<br>`5 N use function '__builtin_labs' instead` | the same | the same | always given |
| `i = abs(l);` | `5 W absolute value function 'abs' given an argument of type 'long' but has parameter of type 'int' which may cause truncation of value [-Wabsolute-value]`<br>`5 N use function 'labs' instead`<br>`5 N include the header <stdlib.h> or explicitly provide a declaration for 'labs'` | the same | the same | always given |
| `i = __builtin_fabs(i);` | `5 W using floating point absolute value function '__builtin_fabs' when argument is of integer type [-Wabsolute-value]`<br>`5 N use function '__builtin_abs' instead` | the same | the same | always given |
| `memset(p, 0, sizeof p);` | `21 W 'memset' call operates on objects of type 'int' while the size is based on a different type 'int *' [-Wsizeof-pointer-memaccess]`<br>`21 N did you mean to dereference the argument to 'sizeof' (and multiply it by the number of elements)?` | the same | the same | always given |
| `memset(p, sizeof p, 0);` | `21 W 'size' argument to memset is '0'; did you mean to transpose the last two arguments? [-Wmemset-transposed-args]`<br>`21 N parenthesize the third argument to silence` | the same | the same | always given |
| `*vp;` | `1 X ISO C does not allow indirection on operand of type 'void *' [-Wvoid-ptr-dereference]`<br>`1 W expression result unused [-Wunused-value]` | `1 X ISO C does not allow indirection on operand of type 'void *' [-Wvoid-ptr-dereference]` | the same | withheld |
| `int x[-1];` | `7 E 'x' declared as an array with a negative size` | the same | the same | always given |
| `int x[0];` | `7 P zero size arrays are an extension [-Wzero-length-array]` | the same | the same | always given |
| `int x = x;` | — | — | — | none |
| `i =- 1;` | `3 W use of unary operator that may be intended as compound assignment (-=)` | the same | the same | always given |
| `i = 'abc';` | `5 W multi-character character constant [-Wmultichar]` | the same | the same | always given |
| `k = i == 5000000000;` | `7 W result of comparison of constant 5000000000 with expression of type 'int' is always false [-Wtautological-constant-out-of-range-compare]` | — | the same | withheld |
| `k = c < 1000;` | `7 W result of comparison of constant 1000 with expression of type 'char' is always true [-Wtautological-constant-out-of-range-compare]` | — | the same | withheld |
| `k = b == 2;` | `7 W result of comparison of constant 2 with expression of type '_Bool' is always false [-Wtautological-constant-out-of-range-compare]` | — | the same | withheld |
| `k = (i & 8) == 1;` | — | — | — | none |
| `k = (i \| 8) == 1;` | — | — | — | none |
| `k = i % 4 == 5;` | — | — | — | none |
| `k = i < 0 && i > 0;` | — | — | — | none |
| `k = (i == 1 \|\| i != 1);` | — | — | — | none |
| `k = !!i > 1;` | `9 W result of comparison of constant 1 with boolean expression is always false [-Wtautological-constant-compare]` | — | the same | withheld |
| `k = !p < 0;` | `5 W logical not is only applied to the left hand side of this comparison [-Wlogical-not-parentheses]`<br>`5 N add parentheses after the '!' to evaluate the comparison first`<br>`5 N add parentheses around left hand side expression to silence this warning`<br>`8 W result of comparison of constant 0 with boolean expression is always false [-Wtautological-constant-compare]` | `5 W logical not is only applied to the left hand side of this comparison [-Wlogical-not-parentheses]`<br>`5 N add parentheses after the '!' to evaluate the comparison first`<br>`5 N add parentheses around left hand side expression to silence this warning` | the same | withheld |
| `if (0) i = i << 40;` | — | — | `14 W shift count >= width of type [-Wshift-count-overflow]` | withheld here (not reached);  reached, an error in the file: `14 W shift count >= width of type [-Wshift-count-overflow]` |
| `if (1) ; else i = i << 40;` | — | — | `21 W shift count >= width of type [-Wshift-count-overflow]` | withheld here (not reached);  reached, an error in the file: `21 W shift count >= width of type [-Wshift-count-overflow]` |
| `i ? i << 40 : 0;` | `7 W shift count >= width of type [-Wshift-count-overflow]`<br>`15 W expression result unused [-Wunused-value]` | — | the same | withheld |
| `k = 0 ? i << 40 : 0;` | — | — | `11 W shift count >= width of type [-Wshift-count-overflow]` | withheld here (not reached);  reached, an error in the file: `11 W shift count >= width of type [-Wshift-count-overflow]` |
| `k = 0 && i << 40;` | — | — | `12 W shift count >= width of type [-Wshift-count-overflow]` | withheld here (not reached);  reached, an error in the file: `12 W shift count >= width of type [-Wshift-count-overflow]` |
| `k = 1 \|\| i << 40;` | — | — | `12 W shift count >= width of type [-Wshift-count-overflow]` | withheld here (not reached);  reached, an error in the file: `12 W shift count >= width of type [-Wshift-count-overflow]` |
| `while (0) i = i << 40;` | — | — | `17 W shift count >= width of type [-Wshift-count-overflow]` | withheld here (not reached);  reached, an error in the file: `17 W shift count >= width of type [-Wshift-count-overflow]` |
| `for (; 0; i = i << 40) ;` | — | — | `17 W shift count >= width of type [-Wshift-count-overflow]` | withheld here (not reached);  reached, an error in the file: `17 W shift count >= width of type [-Wshift-count-overflow]` |
| `static int x = 1 << 40;` | `18 W shift count >= width of type [-Wshift-count-overflow]` | — | the same | withheld |
| `int x[1 << 40];` | `7 E 'x' declared as an array with a negative size` | the same | the same | always given |
| `k = sizeof(i << 40);` | — | — | — | none |
| `sizeof(int[i << 40]);` | `14 W shift count >= width of type [-Wshift-count-overflow]`<br>`1 W expression result unused [-Wunused-value]` | — | the same | withheld |
| `k = _Generic(i << 40, int: 1);` | — | — | — | none |
| `k = _Generic(i, int: 1, long: i << 40);` | `33 W shift count >= width of type [-Wshift-count-overflow]` | the same | the same | always given |
| `k = __builtin_choose_expr(0, i << 40, 1);` | `32 W shift count >= width of type [-Wshift-count-overflow]` | the same | the same | always given |
| `typeof(i << 40) x;` | `1 D call to undeclared function 'typeof'; ISO C99 and later do not support implicit function declarations [-Wimplicit-function-declaration]`<br>`16 E expected ';' after expression`<br>`17 E use of undeclared identifier 'x'`<br>`10 W shift count >= width of type [-Wshift-count-overflow]` | the same | the same | always given |
| `k = (_Bool)(i << 40);` | `15 W shift count >= width of type [-Wshift-count-overflow]` | — | the same | withheld |
| `goto L; i = i << 40; L: ;` | — | — | `15 W shift count >= width of type [-Wshift-count-overflow]` | withheld here (not reached);  reached, an error in the file: `15 W shift count >= width of type [-Wshift-count-overflow]` |
| `die(); i = i << 40;` | — | — | `14 W shift count >= width of type [-Wshift-count-overflow]` | withheld here (not reached);  reached, an error in the file: `14 W shift count >= width of type [-Wshift-count-overflow]` |
| `(void)(i << 40);` | `10 W shift count >= width of type [-Wshift-count-overflow]` | — | the same | withheld |
| `int x = 1, y = x << 40;` | `18 W shift count >= width of type [-Wshift-count-overflow]` | — | the same | withheld |
| `typedef int T[i << 40];` | — | — | — | none |
| `struct { int a; } t = { i << 40 };` | `27 W shift count >= width of type [-Wshift-count-overflow]` | — | the same | withheld |
| `k = (int[1]){0}[2];` | `5 W array index 2 is past the end of the array (that has type 'int[1]') [-Warray-bounds]` | — | the same | withheld |
| `int x[2]; x[2] = 1;` | `11 W array index 2 is past the end of the array (that has type 'int[2]') [-Warray-bounds]`<br>`1 N array 'x' declared here` | — | the same | withheld |
| `int x[2] = {1, 2}; k = x[ci + 1];` | `24 W array index 2 is past the end of the array (that has type 'int[2]') [-Warray-bounds]`<br>`1 N array 'x' declared here` | — | the same | withheld |
| `static int x[2]; k = x[2];` | `22 W array index 2 is past the end of the array (that has type 'int[2]') [-Warray-bounds]`<br>`1 N array 'x' declared here` | — | the same | withheld |
| `s = *(struct S *)0;` | `5 W indirection of non-volatile null pointer will be deleted, not trap [-Wnull-dereference]`<br>`5 N consider using __builtin_trap() or qualifying pointer with 'volatile'` | — | the same | withheld |

#### `7-reach2`: what waits, by place

| input | reached | after `return;` | after `return;`, an error in the file | |
|---|---|---|---|---|
| `int x[i << 40];` | — | — | — | none |
| `static int x[1 << 33 >> 33];` | `14 E 'x' declared as an array with a negative size` | the same | the same | always given |
| `typedef int T[i << 40];` | — | — | — | none |
| `int (*x)[i << 40];` | — | — | — | none |
| `(void)sizeof(int[i << 40]);` | `20 W shift count >= width of type [-Wshift-count-overflow]` | — | the same | withheld |
| `p = (int *)(int (*)[i << 40])p;` | — | — | — | none |
| `__typeof__(i << 40) x;` | — | — | — | none |
| `(void)__builtin_types_compatible_p(int[1 << 33 ? 2 : 3], int);` | `42 W converting the result of '<<' to a boolean always evaluates to true [-Wtautological-constant-compare]` | the same | the same | always given |
| `enum { Q1 = 1 << 33 };` | — | — | — | none |
| `struct { int a : 1 << 33 ? 2 : 3; } x;` | `20 W converting the result of '<<' to a boolean always evaluates to true [-Wtautological-constant-compare]` | the same | the same | always given |
| `_Static_assert(1 << 33 \|\| 1, "");` | `18 W converting the result of '<<' to a boolean always evaluates to true [-Wtautological-constant-compare]` | the same | the same | always given |
| `switch (i) { case 1 << 33: ; }` | — | — | — | none |
| `switch (i) { case 5000000000 == 0 ? 1 : 2: ; }` | — | — | — | none |
| `_Alignas(1 << 33 ? 16 : 8) int x;` | `12 W converting the result of '<<' to a boolean always evaluates to true [-Wtautological-constant-compare]` | the same | the same | always given |
| `extern int x[(1 << 33) + 3];` | `14 E 'x' declared as an array with a negative size` | the same | the same | always given |
| `int x[3] = { [1 << 33 ? 1 : 2] = 1 };` | `17 W converting the result of '<<' to a boolean always evaluates to true [-Wtautological-constant-compare]`<br>`17 W shift count >= width of type [-Wshift-count-overflow]` | the same | the same | always given |
| `static int *x = &arr[5];` | `18 W array index 5 is past the end of the array (that has type 'int[3]') [-Warray-bounds]` | — | the same | withheld |
| `static int x = 300; static char y = 300;` | `37 W implicit conversion from 'int' to 'char' changes value from 300 to 44 [-Wconstant-conversion]` | — | the same | withheld |
| `struct S x = { 5000000000 };` | `16 W implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704 [-Wconstant-conversion]` | — | the same | withheld |
| `ps = &(struct S){ 5000000000 };` | `19 W implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704 [-Wconstant-conversion]` | — | the same | withheld |
| `f1(arr[5]);` | `4 W array index 5 is past the end of the array (that has type 'int[3]') [-Warray-bounds]` | — | the same | withheld |
| `return arr[5], (void)0;` | `1 P void function 'f' should not return void expression [-Wpedantic]`<br>`13 W left operand of comma operator has no effect [-Wunused-value]`<br>`8 W array index 5 is past the end of the array (that has type 'int[3]') [-Warray-bounds]` | `1 P void function 'f' should not return void expression [-Wpedantic]` | the same | withheld |
| `if (arr[5]) { }` | `5 W array index 5 is past the end of the array (that has type 'int[3]') [-Warray-bounds]` | — | the same | withheld |
| `while (arr[5]) { }` | `8 W array index 5 is past the end of the array (that has type 'int[3]') [-Warray-bounds]` | — | the same | withheld |
| `for (int x = arr[5]; ; ) ;` | `14 W array index 5 is past the end of the array (that has type 'int[3]') [-Warray-bounds]` | — | the same | withheld |
| `switch (arr[5]) { case 1: ; }` | `9 W array index 5 is past the end of the array (that has type 'int[3]') [-Warray-bounds]` | — | the same | withheld |
| `i = (0, arr[5]);` | `6 W left operand of comma operator has no effect [-Wunused-value]`<br>`9 W array index 5 is past the end of the array (that has type 'int[3]') [-Warray-bounds]` | — | the same | withheld |
| `(void)({ arr[5]; });` | `8 P use of GNU statement expression extension [-Wgnu-statement-expression]`<br>`10 W array index 5 is past the end of the array (that has type 'int[3]') [-Warray-bounds]` | `8 P use of GNU statement expression extension [-Wgnu-statement-expression]` | the same | withheld |
| `L: i = arr[5]; goto L;` | `8 W array index 5 is past the end of the array (that has type 'int[3]') [-Warray-bounds]` | — | the same | withheld |
| `f1(1, 2 << 40);` | `7 E too many arguments to function call, expected 1, have 2`<br>`9 W shift count >= width of type [-Wshift-count-overflow]` | the same | the same | always given |

#### `7-self`: an object and itself

Prelude as `7-unused`.

| input | Clang 18 |
|---|---|
| `i = i;` | — |
| `(i) = i;` | — |
| `i = (i);` | — |
| `i = (int)i;` | — |
| `s = s;` | — |
| `s.a = s.a;` | — |
| `ps->a = ps->a;` | — |
| `arr[1] = arr[1];` | — |
| `arr[i] = arr[i];` | — |
| `*p = *p;` | — |
| `p = p;` | — |
| `vi = vi;` | — |
| `i += i;` | — |
| `i -= i;` | — |
| `i &= i;` | — |
| `i \|= i;` | — |
| `i ^= i;` | — |
| `i /= i;` | — |
| `int x = 1; x = x;` | — |
| `int x = x;` | — |
| `int x = x + 1;` | — |
| `int x = sizeof x;` | — |
| `int x = (x);` | — |
| `int *q = &q[1];` | — |
| `int *q = q;` | — |
| `int x = f1(x);` | — |
| `static int x = x;` | `16 E initializer element is not a compile-time constant` |
| `int x = x = 1;` | — |
| `int x = (int)x;` | — |
| `struct S t = t;` | — |
| `struct S t = { .a = t.b };` | — |
| `int x[2] = { x[0] };` | — |
| `k = i == i;` | `7 W self-comparison always evaluates to true [-Wtautological-compare]` |
| `k = i != i;` | `7 W self-comparison always evaluates to false [-Wtautological-compare]` |
| `k = i < i;` | `7 W self-comparison always evaluates to false [-Wtautological-compare]` |
| `k = i - i;` | — |
| `k = i & i;` | — |
| `k = arr == arr;` | `9 W self-comparison always evaluates to true [-Wtautological-compare]` |
| `k = arr[1] == arr[1];` | `12 W self-comparison always evaluates to true [-Wtautological-compare]` |
| `k = p == p;` | `7 W self-comparison always evaluates to true [-Wtautological-compare]` |
| `k = d == d;` | — |
| `k = ps->a == ps->a;` | `11 W self-comparison always evaluates to true [-Wtautological-compare]` |
| `k = vi == vi;` | `8 W self-comparison always evaluates to true [-Wtautological-compare]` |
| `k = i && i;` | — |
| `if (i == i) { }` | `7 W self-comparison always evaluates to true [-Wtautological-compare]` |
| `while (i == i) { }` | `10 W self-comparison always evaluates to true [-Wtautological-compare]` |
| `s = s, i = j;` | — |
| `ai = ai;` | — |
| `(void)(i = i);` | — |
| `i = i = 1;` | `7 W multiple unsequenced modifications to 'i' [-Wunsequenced]` |
| `k = arr == p;` | — |
| `int a[2], b2[2]; k = a == b2;` | `24 W array comparison always evaluates to false [-Wtautological-compare]` |
| `k = f0 == f0;` | `8 W self-comparison always evaluates to true [-Wtautological-compare]` |
| `k = &i == &i;` | — |
| `k = &i == 0;` | `6 W comparison of address of 'i' equal to a null pointer is always false [-Wtautological-pointer-compare]` |
| `k = arr == 0;` | `5 W comparison of array 'arr' equal to a null pointer is always false [-Wtautological-pointer-compare]` |

#### `7-switch-enum`: `switch` over an enumeration

Added to the prelude:

```c
enum T3 { TA, TB, TC, TD, TE } t3; enum F { FA = 1, FB = 2, FC = 4 } fl2; enum
__attribute__((flag_enum)) FL { X1 = 1, X2 = 2 } xf; enum One { O1 } one; enum Dup { D1, D2 = 0,
D3 } dup; typedef enum { AN1, AN2 } An; An an; enum Neg { M1 = -1, M2 } ng; enum Un { U1
__attribute__((unavailable)), U2, U3 __attribute__((deprecated)) } uu;
```

| input | Clang 18 |
|---|---|
| `switch (e) { }` | `9 W enumeration values 'EA', 'EB', and 'EC' not handled in switch [-Wswitch]` |
| `switch (e) { case EA: ; }` | `9 W enumeration values 'EB' and 'EC' not handled in switch [-Wswitch]` |
| `switch (e) { case EA: case EB: ; }` | `9 W enumeration value 'EC' not handled in switch [-Wswitch]` |
| `switch (e) { default: ; }` | — |
| `switch (e) { case EA: ; default: ; }` | — |
| `switch (e) { case EA: case EB: case EC: ; default: ; }` | — |
| `switch (t3) { }` | `9 W 5 enumeration values not handled in switch: 'TA', 'TB', 'TC'... [-Wswitch]` |
| `switch (t3) { case TA: ; }` | `9 W 4 enumeration values not handled in switch: 'TB', 'TC', 'TD'... [-Wswitch]` |
| `switch (t3) { case TA: case TB: ; }` | `9 W enumeration values 'TC', 'TD', and 'TE' not handled in switch [-Wswitch]` |
| `switch (t3) { case TA: case TB: case TC: ; }` | `9 W enumeration values 'TD' and 'TE' not handled in switch [-Wswitch]` |
| `switch (t3) { case TA ... TD: ; }` | `23 P use of GNU case range extension [-Wgnu-case-range]`<br>`9 W enumeration value 'TE' not handled in switch [-Wswitch]` |
| `switch (one) { }` | `9 W enumeration value 'O1' not handled in switch [-Wswitch]` |
| `switch (dup) { case D1: ; }` | `9 W enumeration value 'D3' not handled in switch [-Wswitch]` |
| `switch (dup) { case D3: ; }` | `9 W enumeration value 'D1' not handled in switch [-Wswitch]` |
| `switch (dup) { }` | `9 W enumeration values 'D1' and 'D3' not handled in switch [-Wswitch]` |
| `switch (an) { case AN1: ; }` | `9 W enumeration value 'AN2' not handled in switch [-Wswitch]` |
| `switch (an) { case AN1: case 7: ; }` | `30 W case value not in enumerated type 'An' [-Wswitch]`<br>`9 W enumeration value 'AN2' not handled in switch [-Wswitch]` |
| `switch (e) { case 0: case 1: case 5: ; }` | — |
| `switch (e) { case 2: ; default: ; }` | `19 W case value not in enumerated type 'enum E' [-Wswitch]` |
| `switch (e) { case EA: case EB: case EC: case 6: case 7: ; }` | `46 W case value not in enumerated type 'enum E' [-Wswitch]`<br>`54 W case value not in enumerated type 'enum E' [-Wswitch]` |
| `switch (e) { case TA: ; default: ; }` | — |
| `switch (e) { case TB: case EC: case EA: ; }` | — |
| `switch (fl2) { case 3: ; default: ; }` | `21 W case value not in enumerated type 'enum F' [-Wswitch]` |
| `switch (xf) { case 3: ; default: ; }` | — |
| `switch (xf) { case 4: ; default: ; }` | `20 W case value not in enumerated type 'enum FL' [-Wswitch]` |
| `switch (xf) { case 1: ; case 2: ; case 0: ; }` | — |
| `switch ((int)e) { case EA: ; }` | — |
| `switch ((enum E)i) { case EA: ; }` | `9 W enumeration values 'EB' and 'EC' not handled in switch [-Wswitch]` |
| `switch (e + 0) { case EA: ; }` | — |
| `switch ((e)) { case EA: ; }` | `9 W enumeration values 'EB' and 'EC' not handled in switch [-Wswitch]` |
| `switch (e & 1) { case EA: ; }` | — |
| `switch (e = EA) { case EA: ; }` | `9 W enumeration values 'EB' and 'EC' not handled in switch [-Wswitch]` |
| `switch (i ? e : e) { case EA: ; }` | — |
| `switch (i) { case EA: ; }` | — |
| `switch (ng) { case M1: ; }` | `9 W enumeration value 'M2' not handled in switch [-Wswitch]` |
| `switch (ng) { case 4294967295: case M2: ; }` | `20 W overflow converting case value to switch condition type (4294967295 to -1) [-Wswitch]` |
| `switch (e) { case EA: ; case EB: ; case EC: ; case -1: ; }` | `52 W case value not in enumerated type 'enum E' [-Wswitch]` |
| `switch (uu) { }` | `9 W enumeration value 'U2' not handled in switch [-Wswitch]` |
| `switch (uu) { case U2: ; }` | — |
| `switch (e) { case EA ... EC: ; }` | `22 P use of GNU case range extension [-Wgnu-case-range]` |
| `switch (e) { case 0 ... 9: ; }` | `21 P use of GNU case range extension [-Wgnu-case-range]`<br>`25 W case value not in enumerated type 'enum E' [-Wswitch]` |
| `switch (e) case EA: ;` | `9 W enumeration values 'EB' and 'EC' not handled in switch [-Wswitch]` |
| `switch (e) ;` | `9 W enumeration values 'EA', 'EB', and 'EC' not handled in switch [-Wswitch]`<br>`12 W switch statement has empty body [-Wempty-body]`<br>`12 N put the semicolon on a separate line to silence this warning` |
| `const enum E ce = EA; switch (ce) { }` | `31 W no case matching constant switch condition '0'` |
| `switch (EA) { case EB: ; }` | `9 W no case matching constant switch condition '0'` |
| `switch (e) { case EA: ; case EA: ; }` | `30 E duplicate case value 'EA'`<br>`19 N previous case defined here` |
| `switch (e) { case EA: ; case j: ; }` | `30 E expression is not an integer constant expression` |
| `switch (e) { case 300000000000: ; default: ; }` | `19 W overflow converting case value to switch condition type (300000000000 to 3647256576) [-Wswitch]`<br>`19 W case value not in enumerated type 'enum E' [-Wswitch]` |
| `__extension__ ({ e; }); switch (({ e; })) { case EA: ; }` | `34 P use of GNU statement expression extension [-Wgnu-statement-expression]`<br>`33 W enumeration values 'EB' and 'EC' not handled in switch [-Wswitch]`<br>`18 W expression result unused [-Wunused-value]` |
| `switch (*(enum E *)p) { case EA: ; }` | `9 W enumeration values 'EB' and 'EC' not handled in switch [-Wswitch]` |
| `switch ((i, e)) { case EA: ; }` | `9 W enumeration values 'EB' and 'EC' not handled in switch [-Wswitch]`<br>`10 W left operand of comma operator has no effect [-Wunused-value]` |

#### `7-unused`: unused results

Added to the prelude:

```c
__attribute__((warn_unused_result)) int wur(void); __attribute__((warn_unused_result("why"))) int
wurm(void); __attribute__((pure)) int pu(int); __attribute__((const)) int co(int); struct
__attribute__((warn_unused_result)) R { int a; } rs(void); struct
__attribute__((warn_unused_result)) R *rp(void); __attribute__((pure)) void pv(void); struct BF {
int m : 3; } bf; int strcmp(const char *, const char *); int abs(int);
__attribute__((warn_unused_result)) void *wup(void);
```

| input | Clang 18 |
|---|---|
| `i;` | `1 W expression result unused [-Wunused-value]` |
| `1;` | `1 W expression result unused [-Wunused-value]` |
| `(i);` | `2 W expression result unused [-Wunused-value]` |
| `i + j;` | `3 W expression result unused [-Wunused-value]` |
| `i - j;` | `3 W expression result unused [-Wunused-value]` |
| `i * j;` | `3 W expression result unused [-Wunused-value]` |
| `i / j;` | `3 W expression result unused [-Wunused-value]` |
| `i % j;` | `3 W expression result unused [-Wunused-value]` |
| `i << j;` | `3 W expression result unused [-Wunused-value]` |
| `i & j;` | `3 W expression result unused [-Wunused-value]` |
| `i \| j;` | `3 W expression result unused [-Wunused-value]` |
| `i ^ j;` | `3 W expression result unused [-Wunused-value]` |
| `i && j;` | `3 W expression result unused [-Wunused-value]` |
| `i \|\| j;` | `3 W expression result unused [-Wunused-value]` |
| `i && f0();` | — |
| `i \|\| (j = 1);` | — |
| `i && (fv(), 1);` | `3 W expression result unused [-Wunused-value]` |
| `i && (fv(), j);` | `3 W expression result unused [-Wunused-value]` |
| `i == 1;` | `3 W equality comparison result unused [-Wunused-comparison]`<br>`3 N use '=' to turn this equality comparison into an assignment` |
| `i != 1;` | `3 W inequality comparison result unused [-Wunused-comparison]`<br>`3 N use '|=' to turn this inequality comparison into an or-assignment` |
| `i < 1;` | `3 W relational comparison result unused [-Wunused-comparison]` |
| `i > 1;` | `3 W relational comparison result unused [-Wunused-comparison]` |
| `i <= j;` | `3 W relational comparison result unused [-Wunused-comparison]` |
| `i >= j;` | `3 W relational comparison result unused [-Wunused-comparison]` |
| `(i == 1);` | `4 W expression result unused [-Wunused-value]` |
| `((i == 1));` | `5 W expression result unused [-Wunused-value]` |
| `p == 0;` | `3 W equality comparison result unused [-Wunused-comparison]`<br>`3 N use '=' to turn this equality comparison into an assignment` |
| `arr[1];` | `6 W expression result unused [-Wunused-value]` |
| `arr;` | `1 W expression result unused [-Wunused-value]` |
| `*p;` | `1 W expression result unused [-Wunused-value]` |
| `&i;` | `1 W expression result unused [-Wunused-value]` |
| `-i;` | `1 W expression result unused [-Wunused-value]` |
| `+i;` | `1 W expression result unused [-Wunused-value]` |
| `!i;` | `1 W expression result unused [-Wunused-value]` |
| `~i;` | `1 W expression result unused [-Wunused-value]` |
| `i++;` | — |
| `++i;` | — |
| `--i;` | — |
| `i = 1;` | — |
| `i += 1;` | — |
| `(i = 1);` | — |
| `ps->a;` | `5 W expression result unused [-Wunused-value]` |
| `s.a;` | `3 W expression result unused [-Wunused-value]` |
| `s;` | `1 W expression result unused [-Wunused-value]` |
| `f0();` | — |
| `f0;` | `1 W expression result unused [-Wunused-value]` |
| `fp;` | `1 W expression result unused [-Wunused-value]` |
| `fv;` | `1 W expression result unused [-Wunused-value]` |
| `fv();` | — |
| `sizeof(i);` | `1 W expression result unused [-Wunused-value]` |
| `sizeof i;` | `1 W expression result unused [-Wunused-value]` |
| `_Alignof(int);` | `1 W expression result unused [-Wunused-value]` |
| `"x";` | `1 W expression result unused [-Wunused-value]` |
| `'a';` | `1 W expression result unused [-Wunused-value]` |
| `1.5;` | `1 W expression result unused [-Wunused-value]` |
| `(int)i;` | `1 W expression result unused [-Wunused-value]` |
| `(void)i;` | — |
| `(void)0;` | — |
| `(int)f0();` | `1 W expression result unused [-Wunused-value]` |
| `(char)f0();` | `1 W expression result unused [-Wunused-value]` |
| `(_Bool)f1(1);` | `1 W expression result unused [-Wunused-value]` |
| `(void)f0();` | — |
| `(double)i;` | `1 W expression result unused [-Wunused-value]` |
| `(void *)p;` | `1 W expression result unused; should this cast be to 'void'? [-Wunused-value]` |
| `i ? j : k;` | `9 W expression result unused [-Wunused-value]` |
| `i ? f0() : 0;` | — |
| `i ? f0() : f0();` | — |
| `i ? 1 : 2;` | `9 W expression result unused [-Wunused-value]` |
| `i ? (void)0 : (void)1;` | — |
| `i ? fv() : (void)0;` | — |
| `i ?: j;` | `4 P use of GNU ?: conditional expression extension, omitting middle operand [-Wgnu-conditional-omitted-operand]`<br>`6 W expression result unused [-Wunused-value]` |
| `i ?: f0();` | `4 P use of GNU ?: conditional expression extension, omitting middle operand [-Wgnu-conditional-omitted-operand]` |
| `i, j;` | `1 W left operand of comma operator has no effect [-Wunused-value]`<br>`4 W expression result unused [-Wunused-value]` |
| `i, f0();` | `1 W left operand of comma operator has no effect [-Wunused-value]` |
| `f0(), i;` | `7 W expression result unused [-Wunused-value]` |
| `f0(), f0();` | — |
| `f0(), (void)0;` | — |
| `(void)i, j;` | `10 W expression result unused [-Wunused-value]` |
| `(void)i, (void)j;` | — |
| `i = 1, j;` | `8 W expression result unused [-Wunused-value]` |
| `1, 2, 3;` | `1 W left operand of comma operator has no effect [-Wunused-value]`<br>`4 W left operand of comma operator has no effect [-Wunused-value]`<br>`7 W expression result unused [-Wunused-value]` |
| `i == 1, j == 1;` | `3 W equality comparison result unused [-Wunused-comparison]`<br>`3 N use '=' to turn this equality comparison into an assignment`<br>`11 W expression result unused [-Wunused-value]` |
| `(i, j);` | `2 W left operand of comma operator has no effect [-Wunused-value]`<br>`5 W expression result unused [-Wunused-value]` |
| `vi;` | — |
| `(vi);` | — |
| `(void)vi;` | — |
| `vi + 1;` | `4 W expression result unused [-Wunused-value]` |
| `*(volatile int *)p;` | — |
| `(void)*(volatile int *)p;` | — |
| `ai;` | `1 W expression result unused [-Wunused-value]` |
| `*vp;` | `1 X ISO C does not allow indirection on operand of type 'void *' [-Wvoid-ptr-dereference]`<br>`1 W expression result unused [-Wunused-value]` |
| `(void)*vp;` | `7 X ISO C does not allow indirection on operand of type 'void *' [-Wvoid-ptr-dereference]` |
| `EA;` | `1 W expression result unused [-Wunused-value]` |
| `wur();` | `1 W ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]` |
| `(void)wur();` | — |
| `wur() + 1;` | `7 W expression result unused [-Wunused-value]` |
| `(int)wur();` | `1 W ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]` |
| `wur(), 1;` | `1 W ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]`<br>`8 W expression result unused [-Wunused-value]` |
| `1, wur();` | `4 W ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]`<br>`1 W left operand of comma operator has no effect [-Wunused-value]` |
| `i ? wur() : 0;` | `13 W expression result unused [-Wunused-value]` |
| `(wur());` | `2 W ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]` |
| `wurm();` | `1 W ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]` |
| `i && wur();` | `3 W expression result unused [-Wunused-value]` |
| `i = wur();` | — |
| `pu(1);` | `1 W ignoring return value of function declared with pure attribute [-Wunused-value]` |
| `co(1);` | `1 W ignoring return value of function declared with const attribute [-Wunused-value]` |
| `pv();` | — |
| `(void)pu(1);` | — |
| `pu(i), 1;` | `1 W ignoring return value of function declared with pure attribute [-Wunused-value]`<br>`8 W expression result unused [-Wunused-value]` |
| `rs();` | `1 W ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]` |
| `(void)rs();` | — |
| `rs().a;` | `6 W expression result unused [-Wunused-value]` |
| `rp();` | — |
| `abs(1);` | `1 W ignoring return value of function declared with const attribute [-Wunused-value]` |
| `strcmp("a", "b");` | — |
| `__builtin_abs(1);` | `1 W ignoring return value of function declared with const attribute [-Wunused-value]` |
| `__builtin_expect(i, 1);` | `1 W ignoring return value of function declared with const attribute [-Wunused-value]` |
| `__builtin_strlen("abc");` | — |
| `_Generic(i, int: i, default: 1);` | `18 W expression result unused [-Wunused-value]` |
| `_Generic(i, int: f0(), default: 1);` | — |
| `__builtin_choose_expr(1, i, f0());` | `26 W expression result unused [-Wunused-value]` |
| `(int){1};` | `1 W expression result unused [-Wunused-value]` |
| `(struct S){1};` | `1 W expression result unused [-Wunused-value]` |
| `&(int){1};` | `1 W expression result unused [-Wunused-value]` |
| `(int[]){1, 2};` | `1 W expression result unused [-Wunused-value]` |
| `bf.m;` | `4 W expression result unused [-Wunused-value]` |
| `cd;` | `1 W expression result unused [-Wunused-value]` |
| `i == 1 \|\| j == 2;` | `8 W expression result unused [-Wunused-value]` |
| `!(i == 1);` | `1 W expression result unused [-Wunused-value]` |
| `- f0();` | `1 W expression result unused [-Wunused-value]` |
| `*fp;` | `1 W expression result unused [-Wunused-value]` |
| `(*fp)(1);` | — |
| `(i ? j : k);` | `10 W expression result unused [-Wunused-value]` |
| `i + f0();` | `3 W expression result unused [-Wunused-value]` |
| `f0() + f0();` | `6 W expression result unused [-Wunused-value]` |
| `(i = 1) + 1;` | `9 W expression result unused [-Wunused-value]` |
| `__extension__ i;` | `15 W expression result unused [-Wunused-value]` |
| `__func__;` | `1 W expression result unused [-Wunused-value]` |
| `__builtin_offsetof(struct S, a);` | `1 W expression result unused [-Wunused-value]` |
| `__builtin_constant_p(i);` | `1 W ignoring return value of function declared with const attribute [-Wunused-value]` |
| `&p[1];` | `1 W expression result unused [-Wunused-value]` |
| `&*p;` | `1 W expression result unused [-Wunused-value]` |
| `ps++->a;` | `7 W expression result unused [-Wunused-value]` |
| `*p++;` | `1 W expression result unused [-Wunused-value]` |
| `*p++ = 1;` | — |
| `(*p)++;` | — |
| `p[i++];` | `6 W expression result unused [-Wunused-value]` |
| `(char)(i = 1);` | `1 W expression result unused [-Wunused-value]` |
| `((void)0);` | — |
| `((i));` | `3 W expression result unused [-Wunused-value]` |
| `wup();` | `1 W ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]` |
| `(void *)wup();` | `1 W ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]` |
| `__builtin_unreachable();` | — |
| `(void)(i, j);` | `8 W left operand of comma operator has no effect [-Wunused-value]` |
| `(void)(i == 1);` | — |
| `__builtin_trap();` | — |
| `(struct S)s;` | `1 P C99 forbids casting nonscalar type 'struct S' to the same type [-Wpedantic]`<br>`1 W expression result unused [-Wunused-value]` |
| `&fs().a;` | `1 E cannot take the address of an rvalue of type 'int'` |
| `fs().a;` | `6 W expression result unused [-Wunused-value]` |
| `i < 1 == 0;` | `7 W equality comparison result unused [-Wunused-comparison]` |
| `__atomic_load_n(p, 0);` | — |
| `__sync_fetch_and_add(p, 1);` | — |
| `__c11_atomic_load(&ai, 5);` | — |
| `__builtin_types_compatible_p(int, int);` | `1 W expression result unused [-Wunused-value]` |
| `__real__ cd;` | `1 W expression result unused [-Wunused-value]` |
| `0;` | `1 W expression result unused [-Wunused-value]` |
| `((void *)0);` | `2 W expression result unused; should this cast be to 'void'? [-Wunused-value]` |
| `nope;` | `1 E use of undeclared identifier 'nope'` |
| `i = i;` | — |

#### `7-unused-place`: unused results by place

Prelude as `7-unused`.

| input | Clang 18 |
|---|---|
| `if (i) j;` | `8 W expression result unused [-Wunused-value]` |
| `if (i) ; else j;` | `15 W expression result unused [-Wunused-value]` |
| `if (i) j == 1;` | `10 W equality comparison result unused [-Wunused-comparison]`<br>`10 N use '=' to turn this equality comparison into an assignment` |
| `while (i) j;` | `11 W expression result unused [-Wunused-value]` |
| `do j; while (i);` | `4 W expression result unused [-Wunused-value]` |
| `do j == 1; while (i);` | `6 W equality comparison result unused [-Wunused-comparison]`<br>`6 N use '=' to turn this equality comparison into an assignment` |
| `for (i; ; ) ;` | `6 W expression result unused [-Wunused-value]` |
| `for (; ; i) ;` | `10 W expression result unused [-Wunused-value]` |
| `for (i == 1; ; ) ;` | `8 W equality comparison result unused [-Wunused-comparison]`<br>`8 N use '=' to turn this equality comparison into an assignment` |
| `for (; ; i == 1) ;` | `12 W equality comparison result unused [-Wunused-comparison]`<br>`12 N use '=' to turn this equality comparison into an assignment` |
| `for (; i, j; ) ;` | `8 W left operand of comma operator has no effect [-Wunused-value]` |
| `for (; ; ) i;` | `12 W expression result unused [-Wunused-value]` |
| `for (; ; i, j) ;` | `10 W left operand of comma operator has no effect [-Wunused-value]`<br>`13 W expression result unused [-Wunused-value]` |
| `for (i, j; ; ) ;` | `6 W left operand of comma operator has no effect [-Wunused-value]`<br>`9 W expression result unused [-Wunused-value]` |
| `for (; ; i++, j) ;` | `15 W expression result unused [-Wunused-value]` |
| `for (i = 0, j; ; ) ;` | `13 W expression result unused [-Wunused-value]` |
| `L: i;` | `4 W expression result unused [-Wunused-value]` |
| `L: i; goto L;` | `4 W expression result unused [-Wunused-value]` |
| `case_: i == 1;` | `10 W equality comparison result unused [-Wunused-comparison]`<br>`10 N use '=' to turn this equality comparison into an assignment` |
| `switch (i) { case 1: j; }` | `22 W expression result unused [-Wunused-value]` |
| `switch (i) { default: j == 1; }` | `25 W equality comparison result unused [-Wunused-comparison]`<br>`25 N use '=' to turn this equality comparison into an assignment` |
| `{ i; }` | `3 W expression result unused [-Wunused-value]` |
| `if (i, j) ;;` | `11 W if statement has empty body [-Wempty-body]`<br>`11 N put the semicolon on a separate line to silence this warning`<br>`5 W left operand of comma operator has no effect [-Wunused-value]` |
| `while (i, j) { }` | `8 W left operand of comma operator has no effect [-Wunused-value]` |
| `switch (i, j) { }` | `9 W left operand of comma operator has no effect [-Wunused-value]` |
| `if ((void)i, j) { }` | — |
| `i = (j, k);` | `6 W left operand of comma operator has no effect [-Wunused-value]` |
| `f1((i, j));` | `5 W left operand of comma operator has no effect [-Wunused-value]` |
| `arr[(i, j)];` | `6 W left operand of comma operator has no effect [-Wunused-value]`<br>`11 W expression result unused [-Wunused-value]` |
| `int x = (i, j);` | `10 W left operand of comma operator has no effect [-Wunused-value]` |
| `return i, j;` | `1 D void function 'f' should not return a value [-Wreturn-type]`<br>`8 W left operand of comma operator has no effect [-Wunused-value]` |
| `int x[(i, j)];` | `8 W left operand of comma operator has no effect [-Wunused-value]` |
| `__attribute__((unused)) i;` | `25 E expected identifier or '('` |
| `(void)({ i; });` | `8 P use of GNU statement expression extension [-Wgnu-statement-expression]` |
| `(void)({ i; j; });` | `8 P use of GNU statement expression extension [-Wgnu-statement-expression]`<br>`10 W expression result unused [-Wunused-value]` |
| `(void)({ i; j == 1; });` | `8 P use of GNU statement expression extension [-Wgnu-statement-expression]`<br>`10 W expression result unused [-Wunused-value]` |
| `({ i; });` | `2 P use of GNU statement expression extension [-Wgnu-statement-expression]`<br>`4 W expression result unused [-Wunused-value]` |
| `for (wur(); ; wur()) ;` | `6 W ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]`<br>`15 W ignoring return value of function declared with 'warn_unused_result' attribute [-Wunused-result]` |
| `sizeof(i, j);` | `1 W expression result unused [-Wunused-value]` |
| `int x = sizeof(i, j);` | — |
| `i; i;` | `1 W expression result unused [-Wunused-value]`<br>`4 W expression result unused [-Wunused-value]` |
| `; i;` | `3 W expression result unused [-Wunused-value]` |

### B.9 Trees after errors, trees of expression statements

#### `9-errors`: statements with errors

Added to the prelude:

```c
void clean(int *); int vla(int n);
```

| input | Clang 18 | tree |
|---|---|---|
| `if (1 = 2) i = 1; else j = 1;` | `7 E expression is not assignable` | `IfStmt has_else {RecoveryExpr '<dependent type>' contains-errors lvalue {IntegerLiteral 'int' 1, IntegerLiteral 'int' 2}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'j' 'int', IntegerLiteral 'int' 1}}` |
| `if (nope) i = 1;` | `5 E use of undeclared identifier 'nope'` | `IfStmt {RecoveryExpr '<dependent type>' contains-errors lvalue, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `if (i[1]) i = 1;` | `6 E subscripted value is not an array, pointer, or vector` | `IfStmt {RecoveryExpr '_Bool' contains-errors, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `if () i = 1;` | `5 E expected expression` | `IfStmt {RecoveryExpr '_Bool' contains-errors, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `if i) i = 1;` | `4 E expected '(' after 'if'` | `(empty)` |
| `if (s) i = 1; else j = 1;` | `1 E statement requires expression of scalar type ('struct S' invalid)` | `IfStmt has_else {RecoveryExpr '_Bool' contains-errors {Ref 'struct S' lvalue Var 's' 'struct S'}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'j' 'int', IntegerLiteral 'int' 1}}` |
| `while (s) i = 1;` | `1 E statement requires expression of scalar type ('struct S' invalid)` | `WhileStmt {RecoveryExpr '_Bool' contains-errors {Ref 'struct S' lvalue Var 's' 'struct S'}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `while (nope) i = 1;` | `8 E use of undeclared identifier 'nope'` | `WhileStmt {RecoveryExpr '<dependent type>' contains-errors lvalue, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `while (i[1]) i = 1;` | `9 E subscripted value is not an array, pointer, or vector` | `WhileStmt {RecoveryExpr '_Bool' contains-errors, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `while () i = 1;` | `8 E expected expression` | `WhileStmt {RecoveryExpr '_Bool' contains-errors, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `do i = 1; while (s);` | `1 E statement requires expression of scalar type ('struct S' invalid)` | `(empty)` |
| `do i = 1; while (i[1]);` | `19 E subscripted value is not an array, pointer, or vector` | `DoStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}, RecoveryExpr '_Bool' contains-errors}` |
| `do i = 1; while (nope);` | `18 E use of undeclared identifier 'nope'` | `DoStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}, RecoveryExpr '<dependent type>' contains-errors lvalue}` |
| `do i = 1; i = 2;` | `11 E expected 'while' in do/while loop`<br>`1 N to match this 'do'` | `(empty)` |
| `for (nope; nope; nope) i = 1;` | `6 E use of undeclared identifier 'nope'`<br>`12 E use of undeclared identifier 'nope'`<br>`18 E use of undeclared identifier 'nope'` | `ForStmt {<<<NULL>>>, <<<NULL>>>, RecoveryExpr '<dependent type>' contains-errors lvalue, RecoveryExpr '<dependent type>' contains-errors lvalue, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `for (i[1]; i[1]; i[1]) i = 1;` | `7 E subscripted value is not an array, pointer, or vector`<br>`13 E subscripted value is not an array, pointer, or vector`<br>`19 E subscripted value is not an array, pointer, or vector` | `(empty)` |
| `for (; s; ) i = 1;` | `1 E statement requires expression of scalar type ('struct S' invalid)` | `ForStmt {<<<NULL>>>, <<<NULL>>>, RecoveryExpr '_Bool' contains-errors {Ref 'struct S' lvalue Var 's' 'struct S'}, <<<NULL>>>, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `for (i) i = 1;` | `7 E expected ';' in 'for' statement specifier`<br>`7 E expected ';' in 'for' statement specifier`<br>`6 W expression result unused [-Wunused-value]` | `ForStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `for (int x = nope; x; ) i = 1;` | `14 E use of undeclared identifier 'nope'` | `ForStmt {DeclStmt {VarDecl used x 'int' cinit {RecoveryExpr '<dependent type>' contains-errors lvalue}}, <<<NULL>>>, Imp 'int' contains-errors <LValueToRValue> {Ref 'int' contains-errors lvalue Var 'x' 'int'}, <<<NULL>>>, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `for (extern int x; ; ) i = 1;` | `17 E declaration of non-local variable in 'for' loop` | `ForStmt {DeclStmt {VarDecl invalid x 'int' extern}, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `for (typedef int T; ; ) i = 1;` | `18 E non-variable declaration in 'for' loop` | `ForStmt {DeclStmt {TypedefDecl T 'int' {BuiltinType 'int'}}, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `switch (s) { case 1: i = 1; }` | `1 E statement requires expression of integer type ('struct S' invalid)` | `SwitchStmt {RecoveryExpr 'int' contains-errors {Ref 'struct S' lvalue Var 's' 'struct S'}, CompoundStmt {CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}}}` |
| `switch (nope) { case 1: i = 1; }` | `9 E use of undeclared identifier 'nope'` | `SwitchStmt {RecoveryExpr '<dependent type>' contains-errors lvalue, CompoundStmt {CaseStmt {IntegerLiteral 'int' 1, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}}}` |
| `switch (i[1]) { case 1: i = 1; case 1: ; }` | `10 E subscripted value is not an array, pointer, or vector` | `SwitchStmt {RecoveryExpr 'int' contains-errors, CompoundStmt {CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}, CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, NullStmt}}}` |
| `switch () { case 1: i = 1; }` | `9 E expected expression` | `SwitchStmt {RecoveryExpr 'int' contains-errors, CompoundStmt {CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}}}` |
| `switch (d) { case 1: i = 1; }` | `1 E statement requires expression of integer type ('double' invalid)` | `SwitchStmt {RecoveryExpr 'int' contains-errors {Ref 'double' lvalue Var 'd' 'double'}, CompoundStmt {CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}}}` |
| `switch (i) { case 1: ; case 1: i = 1; }` | `29 E duplicate case value '1'`<br>`19 N previous case defined here` | `(empty)` |
| `switch (i) { case j: i = 1; }` | `19 E expression is not an integer constant expression` | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}}` |
| `switch (i) { case nope: i = 1; }` | `19 E use of undeclared identifier 'nope'` | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}}` |
| `switch (i) { case i[1]: i = 1; }` | `20 E subscripted value is not an array, pointer, or vector` | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}}` |
| `switch (i) { case : i = 1; }` | `19 E expected expression` | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}}` |
| `switch (i) { case 1.0: i = 1; }` | `19 E integer constant expression must have integer type, not 'double'` | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}}` |
| `switch (i) { default: ; default: i = 1; }` | `14 E multiple default labels in one switch`<br>`25 N previous case defined here` | `(empty)` |
| `switch (i) { case 1 i = 1; }` | `20 E expected ':' after 'case'` | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}}}` |
| `case 1: i = 1;` | `1 E 'case' statement not in switch statement` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}` |
| `default: i = 1;` | `1 E 'default' statement not in switch statement` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}` |
| `break;` | `1 E 'break' statement not in loop or switch statement` | `(empty)` |
| `continue;` | `1 E 'continue' statement not in loop statement` | `(empty)` |
| `L: ; L: i = 1;` | `6 E redefinition of label 'L'`<br>`1 N previous definition is here` | `LabelStmt 'L' {NullStmt}; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}` |
| `goto L;` | `6 E use of undeclared label 'L'` | `GotoStmt 'L'` |
| `goto 1;` | `6 E expected identifier`<br>`6 W expression result unused [-Wunused-value]` | `IntegerLiteral 'int' 1` |
| `if (i) i = ;` | `12 E expected expression` | `(empty)` |
| `if (i) nope;` | `8 E use of undeclared identifier 'nope'` | `(empty)` |
| `if (i) nope; else j = 1;` | `8 E use of undeclared identifier 'nope'` | `IfStmt has_else {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, NullStmt, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'j' 'int', IntegerLiteral 'int' 1}}` |
| `if (i) else j = 1;` | `8 E expected expression` | `(empty)` |
| `while (i) nope;` | `11 E use of undeclared identifier 'nope'` | `(empty)` |
| `while (i) i = ;` | `15 E expected expression` | `(empty)` |
| `for (;;) nope;` | `10 E use of undeclared identifier 'nope'` | `(empty)` |
| `for (;;) i = ;` | `14 E expected expression` | `(empty)` |
| `L: nope;` | `4 E use of undeclared identifier 'nope'` | `LabelStmt 'L' {NullStmt}` |
| `L: i = ;` | `8 E expected expression` | `LabelStmt 'L' {NullStmt}` |
| `switch (i) { case 1: nope; }` | `22 E use of undeclared identifier 'nope'` | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, NullStmt}}}` |
| `switch (i) { case 1: i = ; }` | `26 E expected expression` | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {CaseStmt {ConstantExpr 'int' {IntegerLiteral 'int' 1}, NullStmt}}}` |
| `switch (i) nope;` | `12 E use of undeclared identifier 'nope'` | `(empty)` |
| `do nope; while (i);` | `4 E use of undeclared identifier 'nope'` | `(empty)` |
| `{ nope; i = 1; }` | `3 E use of undeclared identifier 'nope'` | `CompoundStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `int x = ; i = 1;` | `9 E expected expression` | `DeclStmt {VarDecl x 'int'}; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}` |
| `int x = nope; i = 1;` | `9 E use of undeclared identifier 'nope'` | `DeclStmt {VarDecl x 'int' cinit {RecoveryExpr '<dependent type>' contains-errors lvalue}}; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}` |
| `int x = s; i = 1;` | `5 E initializing 'int' with an expression of incompatible type 'struct S'` | `DeclStmt {VarDecl x 'int' cinit {RecoveryExpr '<dependent type>' contains-errors lvalue {Ref 'struct S' lvalue Var 's' 'struct S'}}}; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}` |
| `nope x; i = 1;` | `1 E use of undeclared identifier 'nope'` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}` |
| `int x[nope]; x[1] = 1;` | `7 E use of undeclared identifier 'nope'` | `DeclStmt {VarDecl referenced invalid x 'int'}; BinaryOperator '<dependent type>' contains-errors '=' {ArraySubscriptExpr '<dependent type>' contains-errors lvalue {Imp '<dependent type>' contains-errors <LValueToRValue> {RecoveryExpr '<dependent type>' contains-errors lvalue {Ref 'int' lvalue Var 'x' 'int'}}, IntegerLiteral 'int' 1}, IntegerLiteral 'int' 1}` |
| `int x[-1]; x[1] = 1;` | `7 E 'x' declared as an array with a negative size` | `DeclStmt {VarDecl referenced invalid x 'int'}; BinaryOperator '<dependent type>' contains-errors '=' {ArraySubscriptExpr '<dependent type>' contains-errors lvalue {Imp '<dependent type>' contains-errors <LValueToRValue> {RecoveryExpr '<dependent type>' contains-errors lvalue {Ref 'int' lvalue Var 'x' 'int'}}, IntegerLiteral 'int' 1}, IntegerLiteral 'int' 1}` |
| `int x, x; x = 1;` | `8 E redefinition of 'x'`<br>`5 N previous definition is here` | `DeclStmt {VarDecl used x 'int', VarDecl invalid x 'int'}; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'x' 'int', IntegerLiteral 'int' 1}` |
| `void x; x;` | `6 E variable has incomplete type 'void'` | `DeclStmt {VarDecl referenced invalid x 'void'}; Imp '<dependent type>' contains-errors <LValueToRValue> {RecoveryExpr '<dependent type>' contains-errors lvalue {Ref 'void' Var 'x' 'void'}}` |
| `struct I x; x;` | `10 E variable has incomplete type 'struct I'`<br>`prelude N forward declaration of 'struct I'` | `DeclStmt {VarDecl referenced invalid x 'struct I'}; Imp '<dependent type>' contains-errors <LValueToRValue> {RecoveryExpr '<dependent type>' contains-errors lvalue {Ref 'struct I' lvalue Var 'x' 'struct I'}}` |
| `static int x = i; x = 1;` | `16 E initializer element is not a compile-time constant` | `DeclStmt {VarDecl used x 'int' static cinit {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}}; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'x' 'int', IntegerLiteral 'int' 1}` |
| `extern int x = 1; x = 1;` | `12 E declaration of block scope identifier with linkage cannot have an initializer` | `DeclStmt {VarDecl referenced invalid x 'int' extern}; BinaryOperator '<dependent type>' contains-errors '=' {RecoveryExpr '<dependent type>' contains-errors lvalue {Ref 'int' lvalue Var 'x' 'int'}, IntegerLiteral 'int' 1}` |
| `int x int y; i = 1;` | `6 E expected ';' at end of declaration` | `DeclStmt {VarDecl x 'int'}; DeclStmt {VarDecl y 'int'}; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}` |
| `return s;` | `1 D void function 'f' should not return a value [-Wreturn-type]` | `ReturnStmt {Imp 'void' <ToVoid> {Imp 'struct S' <LValueToRValue> {Ref 'struct S' lvalue Var 's' 'struct S'}}}` |
| `return i[1];` | `9 E subscripted value is not an array, pointer, or vector` | `(empty)` |
| `return nope;` | `8 E use of undeclared identifier 'nope'` | `ReturnStmt {RecoveryExpr '<dependent type>' contains-errors lvalue}` |
| `return;` | — | `ReturnStmt` |
| `_Static_assert(0, "a"); i = 1;` | `16 E static assertion failed: a` | `DeclStmt {StaticAssertDecl {Imp '_Bool' <IntegralToBoolean> {IntegerLiteral 'int' 0}, StringLiteral 'NULL TYPE' lvalue "a"}}; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}` |
| `int x[i] = { 1 }; x[0] = 1;` | `7 E variable-sized object may not be initialized` | `DeclStmt {VarDecl used x 'int[i]' cinit {RecoveryExpr '<dependent type>' contains-errors lvalue {InitListExpr 'int[i]' {IntegerLiteral 'int' 1}}}}; BinaryOperator 'int' contains-errors '=' {ArraySubscriptExpr 'int' contains-errors lvalue {Imp 'int *' contains-errors <ArrayToPointerDecay> {Ref 'int[i]' contains-errors lvalue Var 'x' 'int[i]'}, IntegerLiteral 'int' 0}, IntegerLiteral 'int' 1}` |
| `static int x[i]; x[0] = 1;` | `12 E variable length array declaration cannot have 'static' storage duration` | `DeclStmt {VarDecl referenced invalid x 'int[i]' static}; BinaryOperator '<dependent type>' contains-errors '=' {ArraySubscriptExpr '<dependent type>' contains-errors lvalue {Imp '<dependent type>' contains-errors <LValueToRValue> {RecoveryExpr '<dependent type>' contains-errors lvalue {Ref 'int[i]' lvalue Var 'x' 'int[i]'}}, IntegerLiteral 'int' 0}, IntegerLiteral 'int' 1}` |
| `i = 1 j = 2;` | `6 E expected ';' after expression` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'j' 'int', IntegerLiteral 'int' 2}` |
| `else i = 1;` | `1 E expected expression` | `(empty)` |
| `{ i = 1` | `8 E expected ';' after expression`<br>`end:2 E expected '}'`<br>`head:14 N to match this '{'` | `CompoundStmt {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `if (i) L: }` | `11 X label at end of compound statement is a C23 extension [-Wc23-extensions]`<br>`end:1 E extraneous closing brace ('}')` | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, LabelStmt 'L' {NullStmt}}` |

#### `9-errors2`: statements with errors, more

| input | Clang 18 | tree |
|---|---|---|
| `for (i[1]; ; ) i = 1;` | `7 E subscripted value is not an array, pointer, or vector` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `for (; i[1]; ) i = 1;` | `9 E subscripted value is not an array, pointer, or vector` | `(empty)` |
| `for (; ; i[1]) i = 1;` | `11 E subscripted value is not an array, pointer, or vector` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `for (1 +; ; ) i = 1;` | `9 E expected expression` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `for (; 1 +; ) i = 1;` | `11 E expected expression` | `(empty)` |
| `for (; ; 1 +) i = 1;` | `13 E expected expression` | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `if (i) j = 1; else nope;` | `20 E use of undeclared identifier 'nope'` | `IfStmt has_else {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'j' 'int', IntegerLiteral 'int' 1}, NullStmt}` |
| `if (i) nope; else nope;` | `8 E use of undeclared identifier 'nope'`<br>`19 E use of undeclared identifier 'nope'` | `(empty)` |
| `return 1 2;` | `1 D void function 'f' should not return a value [-Wreturn-type]`<br>`9 E expected ';' after return statement` | `ReturnStmt {Imp 'void' <ToVoid> {IntegerLiteral 'int' 1}}; NullStmt` |
| `while (i) { break 1; }` | `18 E expected ';' after break statement` | `WhileStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {BreakStmt, NullStmt}}` |
| `do ; while (i) j = 2; i = 1;` | `15 E expected ';' after do/while statement` | `DoStmt {NullStmt, Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}; NullStmt; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}` |
| `goto L j = 2; L: i = 1;` | `7 E expected ';' after goto statement` | `GotoStmt 'L'; NullStmt; LabelStmt 'L' {BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `break j = 2; i = 1;` | `1 E 'break' statement not in loop or switch statement` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'j' 'int', IntegerLiteral 'int' 2}; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}` |
| `while (i) { continue j = 2; i = 1; }` | `21 E expected ';' after continue statement` | `WhileStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, CompoundStmt {ContinueStmt, NullStmt, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}}` |
| `do i = 1; j = 2; i = 3;` | `11 E expected 'while' in do/while loop`<br>`1 N to match this 'do'` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 3}` |
| `int x j = 2; i = 1;` | `6 E expected ';' at end of declaration` | `DeclStmt {VarDecl x 'int'}; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}` |
| `default 1: i = 1;` | `8 E expected ':' after 'default'`<br>`10 E expected ';' after expression`<br>`1 E 'default' statement not in switch statement`<br>`9 W expression result unused [-Wunused-value]` | `IntegerLiteral 'int' 1; BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}` |
| `case 1 i = 1;` | `7 E expected ':' after 'case'`<br>`1 E 'case' statement not in switch statement` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}` |
| `if (int x) i = 1;` | `5 E expected expression` | `IfStmt {RecoveryExpr '_Bool' contains-errors, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `for (int x[-1]; ; ) i = 1;` | `12 E 'x' declared as an array with a negative size` | `ForStmt {DeclStmt {VarDecl invalid x 'int'}, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', IntegerLiteral 'int' 1}}` |
| `{ return 1 }` | `3 D void function 'f' should not return a value [-Wreturn-type]`<br>`11 E expected ';' after return statement` | `CompoundStmt {ReturnStmt {Imp 'void' <ToVoid> {IntegerLiteral 'int' 1}}}` |
| `if (i) int x;` | — | `IfStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int'}}` |
| `while (i) int x;` | — | `WhileStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int'}}` |
| `switch (i) int x;` | — | `SwitchStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int'}}` |
| `for (;;) typedef int T;` | — | `ForStmt {<<<NULL>>>, <<<NULL>>>, <<<NULL>>>, <<<NULL>>>, DeclStmt {TypedefDecl T 'int' {BuiltinType 'int'}}}` |
| `do int x; while (i);` | — | `DoStmt {DeclStmt {VarDecl x 'int'}, Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}` |
| `if (i) ; else int x;` | — | `IfStmt has_else {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, NullStmt, DeclStmt {VarDecl x 'int'}}` |
| `if (i) int x; else ;` | — | `IfStmt has_else {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, DeclStmt {VarDecl x 'int'}, NullStmt}` |

#### `9-exprstmt`: expression statements

Added to the prelude:

```c
void clean(int *); int vla(int n);
```

| input | Clang 18 | tree |
|---|---|---|
| `i;` | `1 W expression result unused [-Wunused-value]` | `Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}` |
| `s;` | `1 W expression result unused [-Wunused-value]` | `Imp 'struct S' <LValueToRValue> {Ref 'struct S' lvalue Var 's' 'struct S'}` |
| `arr;` | `1 W expression result unused [-Wunused-value]` | `Imp 'int *' <ArrayToPointerDecay> {Ref 'int[3]' lvalue Var 'arr' 'int[3]'}` |
| `f0;` | `1 W expression result unused [-Wunused-value]` | `Imp 'int (*)(void)' <FunctionToPointerDecay> {Ref 'int (void)' Function 'f0' 'int (void)'}` |
| `vi;` | — | `Imp 'int' <LValueToRValue> {Ref 'volatile int' lvalue Var 'vi' 'volatile int'}` |
| `*p;` | `1 W expression result unused [-Wunused-value]` | `Imp 'int' <LValueToRValue> {UnaryOperator 'int' lvalue prefix '*' cannot overflow {Imp 'int *' <LValueToRValue> {Ref 'int *' lvalue Var 'p' 'int *'}}}` |
| `ai;` | `1 W expression result unused [-Wunused-value]` | `Imp 'int' <AtomicToNonAtomic> {Imp '_Atomic(int)' <LValueToRValue> {Ref '_Atomic(int)' lvalue Var 'ai' '_Atomic(int)'}}` |
| `fs();` | — | `CallExpr 'struct S' {Imp 'struct S (*)(void)' <FunctionToPointerDecay> {Ref 'struct S (void)' Function 'fs' 'struct S (void)'}}` |
| `(i);` | `2 W expression result unused [-Wunused-value]` | `Imp 'int' <LValueToRValue> {ParenExpr 'int' lvalue {Ref 'int' lvalue Var 'i' 'int'}}` |
| `i, j;` | `1 W left operand of comma operator has no effect [-Wunused-value]`<br>`4 W expression result unused [-Wunused-value]` | `BinaryOperator 'int' ',' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'j' 'int'}}` |
| `i, s;` | `1 W left operand of comma operator has no effect [-Wunused-value]`<br>`4 W expression result unused [-Wunused-value]` | `BinaryOperator 'struct S' ',' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, Imp 'struct S' <LValueToRValue> {Ref 'struct S' lvalue Var 's' 'struct S'}}` |
| `i ? j : k;` | `9 W expression result unused [-Wunused-value]` | `ConditionalOperator 'int' {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'j' 'int'}, Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'k' 'int'}}` |
| `*vp;` | `1 X ISO C does not allow indirection on operand of type 'void *' [-Wvoid-ptr-dereference]`<br>`1 W expression result unused [-Wunused-value]` | `UnaryOperator 'void' prefix '*' cannot overflow {Imp 'void *' <LValueToRValue> {Ref 'void *' lvalue Var 'vp' 'void *'}}` |
| `"a";` | `1 W expression result unused [-Wunused-value]` | `Imp 'char *' <ArrayToPointerDecay> {StringLiteral 'char[2]' lvalue "a"}` |
| `ps->a;` | `5 W expression result unused [-Wunused-value]` | `Imp 'int' <LValueToRValue> {MemberExpr 'int' lvalue ->a {Imp 'struct S *' <LValueToRValue> {Ref 'struct S *' lvalue Var 'ps' 'struct S *'}}}` |
| `for (i; ; j) ;` | `6 W expression result unused [-Wunused-value]`<br>`11 W expression result unused [-Wunused-value]` | `ForStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}, <<<NULL>>>, <<<NULL>>>, Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'j' 'int'}, NullStmt}` |
| `for (s; ; arr) ;` | `6 W expression result unused [-Wunused-value]`<br>`11 W expression result unused [-Wunused-value]` | `ForStmt {Imp 'struct S' <LValueToRValue> {Ref 'struct S' lvalue Var 's' 'struct S'}, <<<NULL>>>, <<<NULL>>>, Imp 'int *' <ArrayToPointerDecay> {Ref 'int[3]' lvalue Var 'arr' 'int[3]'}, NullStmt}` |
| `while (s.a) ;` | — | `WhileStmt {Imp 'int' <LValueToRValue> {MemberExpr 'int' lvalue .a {Ref 'struct S' lvalue Var 's' 'struct S'}}, NullStmt}` |
| `switch (EA) { }` | `9 W no case matching constant switch condition '0'` | `SwitchStmt {Ref 'int' EnumConstant 'EA' 'int', CompoundStmt}` |
| `do ; while (arr);` | `13 W address of array 'arr' will always evaluate to 'true' [-Wpointer-bool-conversion]` | `DoStmt {NullStmt, Imp 'int *' <ArrayToPointerDecay> {Ref 'int[3]' lvalue Var 'arr' 'int[3]'}}` |
| `{ int x[i]; x; }` | `13 W expression result unused [-Wunused-value]` | `CompoundStmt {DeclStmt {VarDecl used x 'int[i]'}, Imp 'int *' <ArrayToPointerDecay> {Ref 'int[i]' lvalue Var 'x' 'int[i]'}}` |
| `(void)arr;` | — | `CStyleCastExpr 'void' <ToVoid> {Imp 'int *' <ArrayToPointerDecay> part_of_explicit_cast {Ref 'int[3]' lvalue Var 'arr' 'int[3]'}}` |
| `(void)s;` | — | `CStyleCastExpr 'void' <ToVoid> {Imp 'struct S' <LValueToRValue> part_of_explicit_cast {Ref 'struct S' lvalue Var 's' 'struct S'}}` |
| `({ i; });` | `2 P use of GNU statement expression extension [-Wgnu-statement-expression]`<br>`4 W expression result unused [-Wunused-value]` | `StmtExpr 'int' {CompoundStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}}` |
| `(void)({ i; });` | `8 P use of GNU statement expression extension [-Wgnu-statement-expression]` | `CStyleCastExpr 'void' <ToVoid> {StmtExpr 'int' {CompoundStmt {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}}}` |
| `i = ({ s; }).a;` | `6 P use of GNU statement expression extension [-Wgnu-statement-expression]` | `BinaryOperator 'int' '=' {Ref 'int' lvalue Var 'i' 'int', MemberExpr 'int' .a {StmtExpr 'struct S' {CompoundStmt {Imp 'struct S' <LValueToRValue> {Ref 'struct S' lvalue Var 's' 'struct S'}}}}}` |
| `return i;` | `1 D void function 'f' should not return a value [-Wreturn-type]` | `ReturnStmt {Imp 'void' <ToVoid> {Imp 'int' <LValueToRValue> {Ref 'int' lvalue Var 'i' 'int'}}}` |
| `sizeof i;` | `1 W expression result unused [-Wunused-value]` | `UnaryExprOrTypeTraitExpr 'unsigned long' sizeof {Ref 'int' lvalue Var 'i' 'int' non_odr_use_unevaluated}` |
