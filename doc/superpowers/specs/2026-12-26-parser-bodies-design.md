# The compiler proper, stage 2: function bodies

## Intent

subc is meant to compile itself. Stage 1 gave it declarations and expressions, stage 1.5 atomic
types; the bodies of functions are still skipped by counting braces. This stage parses and
type-checks them, so that the whole of a C program is in subc's trees when a code generator is
started.

The order of the stages, decided by the owner (2026-12-24): 1.5 atomics (done), **2 (this design)
function bodies**, 2.1 real C programs (such as Lua, zlib, SQLite), their trees compared with
Clang's.

"Correct code gives no diagnostic" does not show that subc understood it: a wrong type or a
missing conversion inside a body would stay silent until code is generated from it. So the owner
decided (2026-12-26) that this stage already compares subc's tree of every body with Clang's, node
by node.

## Goals

1. **Every statement of C11 6.8,** parsed and checked, with Clang 18's diagnostics.
2. **Declarations in blocks:** C11 6.7 with block scope, all storage classes, local tags and
   typedef names, the linkage of local `extern` declarations, variable length arrays, `__func__`.
3. **Function definitions in full,** the old style with an identifier list (K&R) included.
4. **Recovery.** After an error in an expression or a statement, what follows in the same body is
   parsed and checked as Clang does it.
5. **The checks that need the whole function:** labels, jumps into the scope of a variably modified
   type, a missing `return`, warnings withheld in code that cannot be reached.
6. **GNU C in bodies:** inline assembly, statement expressions, labels as values and computed
   `goto`, `case` ranges, local labels, `__auto_type`; at file scope the assembly declaration and
   register variables with an asm label.
7. **The comparison with Clang's trees,** as a tool that stage 2.1 can point at any program.
8. **The finish line** (see "The finish line"): subc's own sources and the headers of the four
   targets.

## Non-goals

- Code generation, and any control-flow graph (approach B below).
- Checks of what library functions are given: format strings (`-Wformat`) and buffer sizes
  (`-Wfortify-source`, `-Wmemset-transposed-args`). They are work of their own and never change
  the code generated. An issue records them.
- Warnings Clang gives only with an option (`-Wall`: unused variables, uninitialized variables).
- Nested functions (Clang refuses them), block literals (stage 1's decision stands), C23.
- `__fp16`, `__float128`, nullability and the other forms of dz 01a29c51-026c that no body of the
  corpus uses.

## Anti-goals

- **A silent wrong tree.** That is what the comparison is for; a difference it is told to accept
  needs a reason written beside it.
- **A tree that a code generator cannot use one function at a time,** because something in it is
  reached from elsewhere, or outlives it by accident.
- **One error hiding the rest of a function,** or one error reported as many.
- **Valid generated code refused** or a stack overflow on it: long `else if` chains, thousands of
  `case` labels, long lists of statements.

## Constraints

Stage 1's (`2026-12-19-parser-declarations-design.md`, "Constraints") and `CLAUDE.md`: `c99core`
has no process-wide state; plain C11 that subc compiles; Clang 18 decides where the standard
leaves a choice, GCC decides layout on Linux. Every deviation from Clang is named, in this
document or where the code makes it.

## Approaches

- **A, chosen by the owner: a statement tree, as in Clang.** Every statement is a node that holds
  the expression trees that exist. What needs the whole function walks the finished tree. The tree
  of each function has its own memory.
- B: the tree and a control-flow graph. The graph is the exact answer to "can this be reached" and
  might serve a code generator, but it would be designed before anyone knows what that needs, and
  nothing in this stage requires it.
- C: no statement tree: the parser hands each checked statement on, as small one-pass compilers
  do. Fast and small, but harder to compare with Clang, and later work on whole functions would
  start with a rewrite.

## Design

### The statement tree

A `Stmt` is a node like `Expr`: a kind, a source range, and the room its kind needs. The kinds are
Clang's: compound, declaration, expression, null, `if`, `switch`, `case`, `default`, `while`, `do`,
`for`, label, `goto`, computed `goto`, `break`, `continue`, `return`, inline assembly, and a
statement with attributes. An expression statement is its expression. Labels, `case` and `default`
hold the statement they are on. Resolved in the tree, so that nobody searches for them again: the
label of a `goto`, the `switch` of a `case` with the constant converted to the promoted type of its
condition, the statement a `break` or `continue` leaves.

Conversions are expression nodes, as everywhere: of a `return` value to the function's type, of a
condition to a value, of the operand of `switch` after its promotion.

A statement declares through the same `Decl` as the file scope. An object of a block gets its
storage duration there (automatic, static, thread), and what its initializer may be follows from
it: a constant for static storage, any expression for automatic storage.

### Memory

A function's body, its statements, their expressions and the initializers of its automatic objects,
is in an arena that is given back when the function is finished and whoever wants the body has seen
it. Everything else stays valid. The expressions of the other external declarations use the same
arena in the same way, so that there is one rule. What stays is in the compilation's arena:

- **every declaration of a block, and every label.** Some are needed later for themselves: those
  with linkage (measured: Clang reports `void f(void) { extern int x; } float x;`), static
  objects, tags and typedef names. The others can be reached from what stays: the bound in
  `extern void g(int (*)[n]);` names the local `n`, the initializer in `static void *t[] = {&&a};`
  a label;
- **types,** and the expression a type holds: the bound of an array, with the conversion sema makes
  of it when the declarator becomes a type, and the operand of a `typeof` that gives a variably
  modified type, which is evaluated then (of another operand a type keeps the text only);
- **the initializers of static objects, and of every object of a `const`-qualified type:** Clang
  takes the value of an automatic one as a constant (`char *const q = "abc"; static char *const r =
  q;`), so that addresses, strings and whole aggregates are copied from it into what stays;
- **what sema keeps for later:** the texts of diagnostics that wait, cached constant values.

Sema has a current arena for expressions and statements, apart from the compilation's. The grammar
selects it: entering the brackets of a declarator, the operand of `typeof` or the initializer of an
object known by then to be static or `const` selects the compilation's, and leaving it goes back.
**All that is built inside such an expression stays with it,** the statements and the automatic
objects' initializers of a statement expression included: in
`typeof(({ int x = 7; x; })) static y;` the 7 stays as long as the type does. Nothing
is moved or copied later.

Giving a body back clears what points into its arena from outside, and only that: the initializer
of the automatic objects whose initializer is in it, the statement of a label that is in it, the
body of the function. Sema notes these as it makes them. Every other pointer to an expression that
sema, a constant value or a declaration keeps is listed, with its arena, in
`../research/2026-12-27-bodies-code.md`, 2.2.

The parser gives each body back as soon as its function is finished and an observer, if there is
one, has seen it: the outputs for tests are such an observer, a code generator will be another. So
every run of every test exercises the rule, and the sanitizer builds check it.

### Recovery

An error in an expression leaves one of two things, as in Clang. Which one belongs to the construct
that reports it, not to the kind of mistake (measured:
`../research/2026-12-26-recovery.md`, 1.1, whose tables are the specification of this section):

- **a node,** like Clang's RecoveryExpr, over the operands as they were parsed: after the errors of
  operators, assignments, calls, member accesses, checked builtins, conversions of initializers and
  the checks of initializer lists, and for a use of an invalid declaration;
- **nothing:** after a syntax error, and after the errors of subscripts, casts, `sizeof`,
  `_Generic`, `offsetof`, `va_arg`, compound literals and malformed constants. An undeclared
  identifier leaves one or the other by its place.

**After a node the parser goes on as after a good expression; after nothing it skips.** After
`(1 = 2;` the missing `)` is reported, after `(1 + ;` only `expected expression`. So "no expression"
gets one meaning, and the bookkeeping that tells its two meanings apart today (`Parser_failed()`
and its marks) goes. This changes stage 1's code more than anything else here, and so it is built
first, alone, against stage 1's tests. It closes dz 01a29be4-99ea and 01a29ce1-c164.

What has an operand with an error is a node of its own kind with three marks, which are Clang's,
each implying the next: it is **not checked** (no operator over it is; its type is not known, or is
shown and means nothing); its **value is not known** (`(int)X`, `sizeof X`: they have a type and are
checked by it); it **contains an error**. The last one is alone where the error is in a branch of
`_Generic` or `__builtin_choose_expr` that is not chosen: type and value are those of the chosen
one. How the marks pass from the operands is a matter of each construct (1.2 there). So `f1(s) + s`
reports the call only, `(int)(1 = 2) + s` both errors. A constant expression whose value is not
known for an error is not reported again; one that contains an error and has a value is evaluated
and checked, but in enumerators, bit-field widths and alignments (1.5 there). A declaration whose
initializer has an error is valid and marked: `int u = undeclared; u + 1;` gives one error. What
else declarations become (a definition or not, `int a[] = {bad}`, a bound or a width with an error,
`typeof` of an error) is as measured there.

A function whose body has an error keeps its tree; a code generator never sees one, as the
compilation has failed.

Statements recover as Clang's parser does (measured: `../research/2026-12-27-bodies-clang.md`,
part 2, whose tables 2.1 and 2.3 are the specification of this paragraph). A missing `;` is
reported; after an expression what follows is a new statement, after `return`, `goto`, `break`,
`continue` and `do` the rest is skipped to the next `;` or closing brace, after a declaration it is
skipped unless another declaration begins there. A statement whose condition is nothing stays, with
its bodies checked.

Four deviations from Clang:

- Where Clang gives up the rest of a function or of the file and subc does not today, subc stays as
  it is: after a designator or an `_Alignas` in which nothing is left inside an open bracket (`int
  b[] = { [1 + };`) Clang skips to the end of the file, subc goes on with the next declaration.
  After an element of a list or an argument with an open bracket (`{(i[1] }`, `f1(i[1];`) both skip.
- Clang reports an undeclared identifier at the end of the full expression, after the errors to its
  right, and offers a correction only if the expression around it is valid with it. subc reports it
  where it stands. (In 9,614 generated inputs this changes the order in 30 and the text in 60.)
- Clang 18 takes a declaration as the body of an `if` or a loop (`if (i) int x;`) without a word,
  even with `-pedantic-errors`. C11's syntax wants a statement there and a diagnostic otherwise
  (5.1.1.3); GCC 13 and later Clangs give the error `expected expression`, and so does subc.
- Clang takes any declaration in the first clause of `for` that declares an object, whatever else it
  declares (`for (int x, g(void);;)`, a tag, an enumerator), without a word. C11 6.8.5p3 allows
  objects only, and GCC gives an error. subc reports it as an extension: a warning with `-pedantic`,
  an error with `-pedantic-errors`, nothing by default.

### Declarations in blocks

The declaration code of stage 1 is used as it is; what is added are the rules that depend on the
scope:

- **Scopes.** The function keeps its labels, which no block hides; the parameters share the scope
  of the body's outermost block (C11 6.2.1p4), `for` has a scope around its clauses, and each `if`,
  `switch` and loop with its parts is a block (6.8.4p3, 6.8.5p5).
- **Linkage** (6.2.2p4 to p7): a local `extern` takes the linkage of a visible declaration, and is
  linked to the entity's other declarations, those of scopes already closed included.
- **Variably modified types** become real: a bound that is not constant makes a variable length
  array, evaluated where the declaration is reached. Where one is not allowed, Clang folds a bound
  it can compute, with the warning it gives at file scope, and so does subc. After
  `const int n = 3;` the arrays of `static int a[n];`, `extern int b[n];`, `int c[n] = {1};` and a
  member `int m[n];` have three elements, while `int q[n];` is of variable length and
  `typedef int T[n]; static T t;` an error. What cannot be folded gets the errors of 6.7.6.2.
- **`__func__`,** `__FUNCTION__` and `__PRETTY_FUNCTION__`, as in Clang.
- **K&R definitions:** the declaration list gives the parameters their types, those not listed are
  `int` with Clang's diagnostic. As in Clang the definition is declared with the prototype made of
  the promoted types of its parameters, a reference to it has the type `int ()`, and its calls are
  checked against that prototype: after `int k(a) float a; {...}` the 1 of `k(1)` is converted to
  `double`, and a wrong number of arguments is a warning.
- **Attributes** that change what a body means are in the tree. `cleanup` belongs to the object
  and names its function. `warn_unused_result`, `pure` and `const` are kept with a function, for
  the warnings about unused results; `fallthrough` is on its statement. The first two and the last
  are dropped silently today. One that changes the code and is not implemented (`musttail`,
  `naked`) is an error, as in stage 1. What else is dropped today and has a diagnostic or a meaning
  in Clang (`noreturn` in a function type, `deprecated`, `unavailable`, `nonnull`, `sentinel`)
  comes with the checks of the whole function; an issue records `enable_if` and `diagnose_if`.
- **Functions used and not defined,** with internal linkage or `inline`, and what an external
  `inline` function may not refer to: Clang's four warnings.
- **Expressions** learn that they are evaluated: an automatic compound literal, reads of objects
  that are no constants, side effects. Every place that says "file scope" today is looked at.

### Checks of the whole function

At the closing brace, in this order: labels used but not defined (one defined twice is reported
where it is defined again), jumps, the warnings that waited, a missing `return`. The warnings that
wait are those which Clang withholds where code cannot run; it gives them at the closing brace, in
the order they arose, and so does subc from the start (part 2), which at first takes all code as
reached. By walks over the tree:

- **Jumps** into the scope of an object with a variably modified type or with `cleanup`, by `goto`,
  `case` or computed `goto`, with Clang's notes; into a statement expression.
- **What can be reached.** Two answers need it: whether control reaches the end of the function (a
  missing `return`, a `noreturn` function that returns), and the warnings that Clang withholds
  where code cannot run (measured: none for `if (0) x = x << 40;`, nor after a `return`, nor after
  a call of a `noreturn` function; given again after a label that a reachable `goto` names). Sema
  keeps each of these warnings with the smallest expression whose evaluation decides it, not with
  the statement: of `x && (1 << 40); 0 && (1 << 40);` Clang warns of the first shift only, though
  both statements run. Warnings Clang gives in any case are not kept. Once the translation unit has
  an error, Clang does no analysis: it gives those warnings unconditionally and no warning of a
  missing `return`, and so does subc. The walk covers
  constant conditions, `&&`, `||`, `?:`, loops without an end, `switch`, `noreturn` calls, and
  `goto`: it goes over the body once and notes the points control can be at and the ways between
  them, which are then followed from the start (repeating the walk until nothing changes took time
  that grew with the square of the labels). It must give Clang's answers; Clang's come from its
  graph, so generated functions are compared with Clang.

### Statement warnings

Those Clang 18 gives by default for statements and conditions: unused results of expressions and
calls, an assignment used as a condition, superfluous parentheses around a comparison, a dangling
`else`, empty bodies, `switch` over an enumeration without some of its values, values not of the
enumeration, overflowing `case` values, the address of a local object returned. They are listed in
the appendix A of `../research/2026-12-27-bodies-clang.md`, each with its default.

The same measurement found warnings of expressions that Clang gives by default at file scope and in
bodies and subc does not have: comparisons that are always true or false, unsequenced
modifications (a walk over each full expression, hit by real code: `i = i++`), the dereference of a
null pointer, `sizeof` of an array divided by that of something else, comparisons with a string
literal, arrays too small for a `static` parameter. They come with these.

### GNU C

- **Inline assembly** is checked for the target as Clang checks it: the operands' constraints,
  that outputs are lvalues, tied operands, symbolic names, the names of clobbered registers, `asm
  goto` with its labels. The template is kept as text, its operand references checked; the
  instructions are not.
- **Statement expressions** are expressions that hold a compound statement; their value is that of
  the last expression statement. At file scope they stay Clang's error.
- **Labels as values and computed `goto`,** `case` ranges, `__label__`, `__auto_type` as in Clang.

`-pedantic` reports each as Clang does.

### Limits and the stack

A brace, parenthesis or bracket nested deeper than 256 is the fatal error it is in Clang. Statements
nest without brackets too (`if (a) if (b) ...`, `else if`, labels on labels): Clang takes 3,000
levels of each. subc parses these without using the machine stack per level, and no walk over a
tree uses the stack per level of nesting either.

### Outputs for tests

- `-Xsubc-dump-decls` also writes the bodies, in the style of the existing dump, for FileCheck
  tests.
- A second hidden option writes the trees for the comparison, in whatever form makes that simplest
  (the builder's choice).

## The comparison with Clang

A script gives the same preprocessed text to subc and to Clang, reads Clang's tree (`-ast-dump`)
and subc's, and compares each function defined in it:

- compared: the kind of every node, its type as written and its canonical type, its value
  category, the kind of each conversion, the operator, the name and the declaration referred to,
  the values of literals and of `case` constants, the initializers, the declarations in blocks
  with their storage, and the attributes that change what a body means;
- not compared: source positions (the tests of diagnostics cover them) and Clang's marks for its
  own use;
- not visible: Clang's dump shows no operand of `typeof` (the expression in a type is there for the
  bound of an array only). The script counts the places where Clang's dump shows less than subc's
  and names them in its report; what the two show there, the type, is compared. Tests cover such
  expressions by writing them as statements too. Before the script is written, a set of inputs
  with every kind of node in every place establishes what each Clang shows;
- a difference that is meant (subc follows C11 or GCC on purpose) is a rule in the script, with
  its reason and the place in a design that decides it. Anything else fails. Where subc's tree
  differs from Clang's today for no reason (dz 01a29be4-9a5d, kinds of conversions), subc changes.

That a body was compared at all is checked too: every function Clang has a body for must be in
subc's output, and the numbers of functions and nodes are recorded and may not fall, like the
totals of the header sweep.

On Linux the reference is Clang 18. On the Mac it is Apple clang, whose version differs; what
differs between the two Clangs is a rule of its own, for that version.

## The finish line

1. **subc's own sources:** every `.c` file of `src/`, bodies included, without a diagnostic other
   than Clang's, and every tree equal to Clang's. A ctest test, where the host has a Clang the
   script knows. They are parsed without any output too, as a user would.
2. **The system headers:** the sweep's `--parse` mode parses the bodies, so that no header clean
   today is lost, and compares their trees: x86-64 and AArch64 on Linux, arm64 and x86-64 on the
   Mac. Measured on Linux: 851 different bodies on x86-64, 356 in AArch64's own headers. The Mac's
   are not counted yet.
3. **Speed and memory:** subc's own sources with `-fsyntax-only` against Clang's, reported.

## Testing

- **FileCheck tests** for each constraint of 6.8 and of declarations in blocks, for recovery and
  for the GNU forms, their texts measured with Clang 18.
- **Unit tests** for the tree, the scopes, the memory rule (a body is given back, its memory
  overwritten, then types, declarations, constant values and waiting diagnostics that stay are used
  while the next functions are parsed), and the stack each parser and walk needs.
- **Generated functions,** valid and invalid, compared with Clang by diagnostics and by tree:
  jumps and reachability above all, where subc's method is not Clang's.
- **The tests of the comparison script,** with a fake Clang, as for the other scripts: that it
  fails on each kind of difference and on a body that is missing.

## The build order

Each part leaves the tree working and tested, and is planned and reviewed on its own.

1. **Recovery:** the error node, stage 1's code moved to it, the two issues closed.
2. **Bodies:** the tree and its memory, blocks, declarations in blocks, `__func__`, K&R
   definitions, all statements of C11 with their constraints but those on jumps into a scope
   (part 4), labels; the dump. After this part subc parses its own sources.
3. **The comparison:** the script and its tests, own sources equal to Clang's.
4. **The whole function:** jumps, reachability, the withheld warnings, the warnings of statements
   and those of expressions that are missing, the attributes named above.
5. **GNU C:** inline assembly, statement expressions, computed `goto` and the rest.
6. **The finish line:** the sweeps on the four targets, what they find, the measurements.

One decision is carried out in part 1, as it touches the same code: what an initializer does not
initialize keeps its value (C11 6.7.9p19), also with elided braces over a subobject that an
expression initialized whole (dz 01a2af38-8445): `.s = (struct S){1, 2, 3, 4}, .s = 9` gives 9 2 3
4. This is one rule for every storage duration. GCC does it for static storage only, and in
automatic objects loses the rest of any expression's value; Clang loses it with elided braces and
keeps it below a designator. The comparison of the trees has a rule for this difference.

## Calls made by the author

- Statements that need GNU C are errors between parts 2 and 5 ("not supported yet", once each);
  headers that have them are the known exceptions of the sweep until part 5, in a recorded list
  like that of the headers a reference rejects (Linux x86-64: 84 headers, through two bodies with
  `asm`; AArch64: none).
- Clang's warning about the difference of two pointers to arrays of variable length ("of zero
  size") is a mistake and is not given.
- Two pragmas Clang reports in a wrong place inside a body (`STDC FP_CONTRACT`, `unroll`), which
  subc drops: an issue.
- `__auto_type`, register variables with an asm label and assembly at file scope come with the GNU
  part although no body of the corpus needs them, because macros in real programs do.
- The walks answer reachability on the tree; if generated functions show answers that cannot be
  made Clang's without a graph, that is brought to the owner, not patched around.

## Left to the builder

- The names of the modules and the split into files; the layout of the nodes.
- The form of the second output and the language features of the script.
- Which statements share functions in the parser, and how depth is kept off the stack.
- The exact list of statement warnings, by measurement within the rule above.
