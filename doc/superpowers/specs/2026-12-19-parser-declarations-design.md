# The compiler proper, stage 1: types, the symbol table and declarations

## Intent

subc's preprocessor reads the system headers of Linux and macOS; there is no parser. This
design starts the compiler proper: the representation of C11 types, a scoped symbol table, a
semantic layer ("sema") and a recursive-descent parser with error recovery. A code generator
comes later, so what this stage builds must be what a code generator can consume: complete C11
types with the target's sizes and alignments, and a typed representation of every declaration.

The work is split by C's grammar into two stages, each finished against real code:

- **Stage 1 (this design): declarations.** Every kind of declaration at file scope, the types
  they name, their layout, their initializers and every expression that can appear in them,
  type-checked. Function bodies are skipped. Finished when every system header of the corpus
  (goal 8) parses with no error and subc's layouts match the reference compilers' on each target.
- **Stage 2 (a later design): function bodies.** Statements, what needs a function context, and
  subc's own sources as the test corpus (subc is meant to compile itself).

GCC compatibility as a stage of its own is parked. GNU extensions are added when the parser
meets them in the system headers: in stage 1, the extensions specified in goal 6.

## Goals

1. **C11 types:** `void`, `_Bool`, the character, integer and floating types (with `_Complex`),
   pointers, arrays (of known size, of unknown size, variable length), functions (prototyped,
   unprototyped, variadic), structures and unions (with bit-fields, flexible array members,
   anonymous members), enumerations, typedef names. Qualifiers `const`, `volatile`, `restrict`.
   **`__int128`** and `unsigned __int128` as real integer types (size and alignment 16 on all
   four targets, rank above `long long`, the usual arithmetic conversions, constant arithmetic in
   128 bits), with the built-in typedef names `__int128_t` and `__uint128_t`: the Linux headers
   on the finish line use them unconditionally (AArch64's `signal.h` reaches `__uint128_t
   vregs[32]`, x86-64's `link.h` uses `__int128_t`). `__SIZEOF_INT128__` stays undefined in
   stage 1, so no header takes another path than in the preprocessor's sweeps.
   **`__builtin_va_list`** as a built-in type per target, with its real shape (it matters for
   parameter adjustment) and layout: on both x86-64 targets an array of one record of 24 bytes,
   alignment 8 (`gp_offset`, `fp_offset`, `overflow_arg_area`, `reg_save_area`); on Linux
   AArch64 a record of 32 bytes, alignment 8 (`__stack`, `__gr_top`, `__vr_top`, `__gr_offs`,
   `__vr_offs`); on Apple arm64 `char *`. subc's own `stdarg.h` and 19 Linux headers per target
   need it.
2. **Layout:** the size and alignment of every complete type, the offset of every member and the
   placement of every bit-field, as each of subc's four targets lays them out
   (`x86_64-linux-gnu`, `aarch64-linux-gnu`, `arm64-apple-macos`, `x86_64-apple-macos`),
   including `_Alignas`, `__attribute__((aligned, packed))` and `#pragma pack`.
3. **Declarations:** everything C11 6.7 allows, at file scope and (for stage 2's use) in blocks:
   storage classes, type specifiers and qualifiers, function specifiers (`inline`,
   `_Noreturn`), alignment specifiers, declarators of any nesting, `struct`/`union`/`enum`
   definitions and forward declarations, `typedef`, `_Static_assert`, initializers (designated,
   with brace elision, string literals for character arrays). When an initializer list
   initializes another member of a union than the one it has, all that was in the union before is
   gone, an expression that initialized it whole included, as C11 6.7.9p19 has it and GCC, not
   Clang, whose diagnostics stay (decided by the owner, 2026-12-25). Items that enter a subobject
   by elided braces update what is in it already, whatever gave it (an expression, a string
   literal, a list), and in an object of any storage duration: the rest keeps its value, by the
   same paragraph and as GCC has it for static storage, not Clang, whose diagnostics stay
   (decided by the owner, 2026-12-26).
4. **C11's constraints on declarations**, all diagnosed: redeclarations must have compatible
   types (and get the composite type), linkage must agree, tags and typedefs must not be
   redefined incompatibly, incomplete types where a complete one is needed, invalid
   combinations of specifiers, bit-field widths, alignment values, and the rest of 6.7's
   constraints.
5. **Constant expressions:** the full expression grammar is parsed (an initializer can be any
   assignment-expression), and sema evaluates the constant expressions declarations need:
   integer constant expressions (array sizes, enum values, bit-field widths, `_Alignas`,
   `_Static_assert`, case values later), arithmetic constant expressions and address constants
   in static initializers. A non-constant initializer of an object with static storage is an
   error.
6. **The GNU extensions the system headers need.** From the macOS SDK: attribute lists `__attribute__((...))` in every position
   GCC allows them, asm labels `__asm("name")` / `__asm__("name")` on declarations, and the
   alternative keywords `__inline`, `__inline__`, `__restrict`, `__restrict__`,
   `__extension__`, `__const`, `__signed`, `__signed__`, `__volatile`, `__volatile__`,
   `__typeof__`, `__alignof__`, and binary integer constants (`0b111`, in the `Spatial/`
   headers), accepted as Clang accepts them (silently by default; Clang's `-pedantic` warns
   `binary integer literals are a GNU extension` at the constant). From the Linux kernel headers (most of the native sweep's
   headers): zero-length arrays (`T a[0]`), empty structures and unions (size 0, as GCC), a
   structure ending in a flexible array member as a member of another structure, and enumeration
   constants beyond `int`. And GNU folding: an expression that is not an integer constant
   expression by C11 6.6 but that Clang folds to a value (`(unsigned long)&((T *)0)->m`) is
   accepted where Clang accepts it. **Each extension is diagnosed exactly as Clang 18 diagnoses
   it**, by default, under a new option `-pedantic` and under `-pedantic-errors`, with Clang's
   texts, `__extension__` suppressing them as in Clang, and every warning dropped in a system
   header as subc already does. The plan lists them in a table (extension, Clang's default,
   Clang's `-pedantic`, text); Clang's behaviour differs per extension (some are silent even
   under `-pedantic-errors`, a flexible-array structure not at the end of another warns by
   default).
7. **Error recovery** good enough that one mistake gives one diagnostic, not a cascade.
8. **The finish line:**
   - **The corpus,** per target: the headers the preprocessor sweep judges `same` (or promised),
     whose preprocessed output, in the sweep's controlled environment, the reference compilers
     also accept with `-fsyntax-only`. A header the reference rejects (a fragment that only works
     when included by another, a header that needs a declaration from elsewhere) is `skipped`
     with its reason, recorded per target and per version of the reference. A promised header the
     reference rejects is a failure to investigate, not a skip. No header leaves the corpus
     because subc fails on it.
   - every header of the corpus on Linux (x86-64 and AArch64) and on macOS (arm64 and x86-64) is
     parsed with no error and no warning, as a system header;
   - for every such header, the layout of every eligible type, the bits of every bit-field, the
     value and the type of every enumeration constant match the reference compilers' (see
     "Testing");
   - a header of the corpus that needs a constant subc cannot evaluate on the host it runs on
     (see "Constant evaluation") is a failure of the finish line, not a skip.

## Non-goals

- Code generation, and anything only a code generator needs.
- Function bodies: their statements, and what needs a function context: `__func__`, labels,
  the evaluation of variable length arrays in blocks (stage 2). K&R-style function definitions
  (identifier lists with declarations) are stage 2 too; unprototyped declarations (`int f();`)
  are stage 1.
- `_Atomic`: subc keeps predefining `__STDC_NO_ATOMICS__`, which by C11 says it supports no
  atomic types; `_Atomic` (as a qualifier or as a specifier) is parsed and reported as not
  supported. GCC and Clang lay out some atomic types differently on Linux (`_Atomic struct {
  char a[3]; }`: size 3 and alignment 1 with GCC 13, 4 and 4 with Clang 18), a question for the
  stage that adds atomics. That is stage 1.5, `2026-12-24-parser-atomics-design.md`.
- GNU extensions the system headers do not need; GCC compatibility in general; C23; C++;
  Objective-C; block literals and the Blocks runtime (`__block`, captures, `Block_layout`),
  and `__BLOCKS__` (see "Blocks and `_Float16`").
- Warnings beyond what C's constraints and the system headers call for (no `-Wall` set).
- Inline assembly statements (they are in function bodies).

## Anti-goals

A stage 1 that technically works but has any of these has failed:

- **Silent wrong layout.** A size, alignment or offset that differs from the platform's ABI
  without an error. A code generator built on it would produce binaries that corrupt memory
  when linked with system libraries.
- **Accepting an invalid declaration silently.** A redeclaration with an incompatible type,
  a constraint violation, a non-constant static initializer: each must be an error, unless it is
  one of the documented extensions of goal 6, diagnosed according to goal 6.
- **A stage 2 that has to rewrite stage 1.** The types, the symbol table, the representation of
  declarations and expressions, and the parser's structure must be the ones stage 2 extends.
- **Process-wide or global state in `c99core`** (see Constraints).
- **Folding a constant in the wrong format, or in the caller's floating-point environment.** A
  floating constant evaluated in the host's format where the target's differs, or under a
  rounding mode, flush-to-zero or excess precision the embedding process set, giving a wrong
  value without a diagnostic.

## Constraints

- Plain C11 that subc itself will compile; the project's rules (`CLAUDE.md`,
  `doc/CodingStyle.md`): `xmalloc` family, `Type_init`/`Type_done` storage passed in, private
  fields with a trailing underscore, doc-comments on everything, files under about 1000 lines,
  `-Wall -Wextra -Werror` with gcc, clang and Apple clang.
- **`c99core` may be embedded in another process:** no global mutable state, no process-wide
  state touched, two compilations alive at once in one process must not interfere. The new
  code is part of `c99core`.
- Where the standard leaves a choice, follow Clang (diagnostic wording included); where Clang and
  GCC differ, Clang; name every deviation. **One exception, for layout on Linux:** subc must
  agree with both GCC and Clang there, and where they ever differ it follows GCC, with which the
  system libraries are built. On macOS the reference is Apple clang.
- No per-call cost to dodge a design problem; benchmarks are measured as for the preprocessor
  (`/tmp/ppbench`), and the parser's cost on the include benchmark is reported against
  `clang -fsyntax-only`.
- The preprocessor's interface (`PP_next()`) is the parser's input; the preprocessor keeps its
  claim on `UniqString::userData`. One change to the preprocessor belongs to stage 1: its lexer
  splits C11's prefixed literals (`u"…"`, `U"…"`, `u8"…"`, `u'…'`, `U'…'`) into an identifier
  and a literal, so a macro named `u` changes `u"x"` into `7"x"` (measured with `subc -E`); they
  must be single tokens (`L"…"` and `L'…'` likewise).

## Approaches

### The staging (decided by the owner: A)

- **A, chosen: declarations first, then function bodies.** Stage 1 is tested against millions of
  lines of real declarations (the system headers) and against the reference compilers' layouts;
  it exercises the hardest part of C, declarators and layout, first.
- B: the whole grammar at once, sema filled in gradually. The parser is never rewritten, but no
  stage is finished against a real corpus for a long time.
- C: a thin slice through everything (`int`, functions, `return`, arithmetic). With no code
  generator there is nothing to run at its end, and the system headers cannot be used until much
  later.

### The macOS SDK in stage 1 (decided by the owner: yes)

On Linux glibc's headers reach subc as plain C11 (subc does not say it is GCC there); eight
common headers preprocess to 2,246 lines with no GNU construct but `__builtin_va_list`. The
macOS SDK accepts only a compiler that says it is GCC, so its output is full of attributes, asm
labels and alternative keywords. Including the SDK in stage 1's finish line brings goal 6 into
stage 1 and doubles the real code it is tested on.

### What the finish line on Linux includes (decided by the owner)

The whole native sweep as goal 8 defines its corpus, the kernel headers included, with their extensions accepted the way
Clang accepts them (goal 6). Alternatives were: the extensions always warned about in user code
(a deviation from Clang), or a finish line of glibc's headers alone with the kernel headers
later.

### 128-bit integers (decided by the owner)

A real integer type (goal 1), since a code generator needs it anyway; the alternative was two
typedef names of size 16 without arithmetic.

### Blocks and `_Float16` (decided by the owner, part 6)

This replaces an earlier non-goal that left blocks out on the assumption that the SDK guards
every `^` with `__BLOCKS__`: it does not. `EndpointSecurity/ESClient.h` and `AppleEXR.h` declare
block typedefs unconditionally, and `math.h` and `tgmath.h` declare `_Float16` functions
unconditionally (facts: `doc/superpowers/research/2026-12-21-blocks-float16.md`).

- **Blocks: block pointer declarators on the two macOS targets only.** `R (^name)(P)` is a block
  pointer type (pointer-sized), in every declarator position, with Clang's diagnostics and
  compatibility; on Linux each `^` is Clang's error `blocks support disabled - compile with
  -fblocks or pick a deployment target that supports them`. `__BLOCKS__` and `__block` are not
  defined (Apple's clang defines both): defining them changes the preprocessing of 196 SDK
  headers and tells programs they may write block literals, which need the Blocks runtime ABI;
  the SDK's alternatives without `__BLOCKS__` have the same layout. A block literal in an
  expression is reported as not supported, with subc's own text (on Linux, Clang's error above).
  Cost if wrong: the `__BLOCKS__` paths of the SDK stay unexercised until a code generator plans
  Blocks.
- **`_Float16`: a real type on the four targets** (binary16, size and alignment 2,
  `_Complex _Float16` too), ranked below `float`, its literals `f16`/`F16`. It is the accepted
  exception to "Constant evaluation"'s rule that a floating value is computed only where the host
  has a type of exactly the target's format: no host type is binary16, but `+ - * /` are folded
  in the host's binary32 and rounded once to binary16 in integer code, which is exact because
  binary32's precision 24 is at least 2 * 11 + 2; conversions into `_Float16` are rounded once
  from the source value in integer code, never through binary32; a decimal `f16` literal is
  converted in binary32 and a binary16 midpoint there decided exactly from its digits. Cost if
  wrong: small.

### Atomics (decided by the owner)

Not in stage 1 (non-goals); the alternative was `_Atomic` with GCC's layout on Linux and Clang's
on macOS, removing `__STDC_NO_ATOMICS__` and adding `stdatomic.h` to the promised headers.

### Where declarations hang (decided by the owner: A)

- **A, chosen: on the identifiers.** Each identifier leads to the innermost visible declaration
  of its name in each name space. A scope records what it declared and restores the outer
  declarations when it ends. Lookup is one pointer. The preprocessor owns
  `UniqString::userData`, so `UniqString` gets a second slot of its own, claimed by the
  compiler proper the way the preprocessor claims the first.
- B: a hash table per scope, searched from the innermost scope out. No change to the identifier
  table, but every lookup walks the scopes, and the parser looks up every identifier that can
  start a declaration (to tell a typedef name from anything else).

### Types (decided by the owner: A)

- **A, chosen: unique type objects and qualifiers beside them.** Each distinct type structure
  (`int`, "pointer to `const int`", a particular `struct`, a function type) exists once in a
  table per compilation, so identical types are the same pointer. A type reference is a small
  struct of the type pointer and the qualifier bits (`const`, `volatile`, `restrict`), passed by
  value, accessed only through functions so that it can later be packed into one word. A typedef
  name is a thin object over its underlying type, so diagnostics can name `size_t`; a canonical
  type strips that, **except what changes layout:** a typedef with an `aligned` attribute
  (raising or lowering) is an attributed type whose alignment is kept through members, arrays,
  `sizeof`/`_Alignof` and `typeof`, while its compatibility is that of the underlying type
  (true for `aligned`; an attribute that changes the represented type, such as a future `mode`
  or vector attribute, is a type of its own). `_Atomic` would be a type object of its own (it can
  change size and alignment). A qualifier on an array type is moved to its element type (C11
  6.7.3p9).
- B: types compared structurally, built freely. Every comparison walks the types, and a code
  generator wants one identity per type anyway.

### Error recovery (decided by the owner: A)

- **A, chosen: the parser skips.** After an error the parser skips to a token where it can
  resume (`;`, the closing bracket of the construct it is in, `}` at the right depth), treating
  nested brackets as units, as Clang and GCC do. The token stream counts the depth of each kind
  of bracket so that a skip knows where it stands.
- B: a layer under the parser that inserts the bracket it finds missing. It recovers neatly from
  a missing `)`, but must guess where the bracket belonged; a wrong guess makes a cascade, and it
  does not help with errors that are not unbalanced brackets.

## The parts

### The token stream

Between the preprocessor and the parser. It:

- takes tokens from `PP_next()`, dropping white space and new-lines;
- turns an identifier that is a keyword into that keyword (C11's keywords, and goal 6's
  alternative spellings on every target: they are in the implementation's name space, so they
  cannot clash with a program's names; `typeof` and `asm` without underscores are not keywords);
- joins adjacent string literals (translation phase 6), with C11's rules for their prefixes, and
  converts numbers and character constants with the existing `ParseHostInt`, `ParseHostFloat`,
  `ParseString` (diagnostics included); a `TOK_OTHER` is an error, as the driver reports today;
- consumes each pragma run whole, before keyword and literal processing and before bracket
  counting, so a brace inside a pragma (`_Pragma("vendor }")`) is never counted: `#pragma pack`
  (with `push`, `pop`, a value, and no value) is acted on by sema, also while a function body or
  an error recovery is being skipped, at the point where the parser logically consumes it (no
  lookahead past a pragma that has not been consumed); a recognized pragma that would change
  layout and that subc does not implement (`#pragma ms_struct`) is an error; every other pragma
  is ignored without a diagnostic;
- keeps a lookahead of a few tokens (C needs two for `identifier :` and for a parenthesized
  type name);
- counts the depth of `(`, `[` and `{` for error recovery; a recovery restores this bookkeeping
  explicitly (it does not undo a `#pragma pack` already consumed).

Wide and UTF literals are decoded for the target's `wchar_t`, `char16_t` and `char32_t`.
Adjacent literals are concatenated after each token's escapes are decoded (an escape never
spans two tokens), with C11's prefix rules and Clang's choice for mixed prefixes (an error for
incompatible ones); an unprefixed piece is converted to the group's encoding, not widened byte
by byte.

### Identifiers and the symbol table

The compiler proper's slot of each identifier points to a record of its own for that
identifier, made when first needed: the keyword it is (set for every keyword at start), and the
heads of its declaration chains in the name spaces C11 6.2.3 has: ordinary identifiers
(objects, functions, typedef names, enumeration constants), tags, labels (stage 2). Members
belong to their structure or union, not to the identifier.

Scopes (file, block, function prototype, and function scope for labels in stage 2) form a stack.
Declaring a name pushes the declaration on its identifier's chain and records it in the current
scope; leaving the scope pops what it recorded. A redeclaration in the same scope is found at
the head of the chain and checked against it; at file scope it is linked to the earlier
declaration (C11 6.2.2 linkage, 6.2.7 composite types).

### Types and layout

The type table belongs to one compilation and lives in an arena (`BumpAlloc`), like every other
object of the compiler proper. Integer types follow the target (`Target` gives the sizes and the
types of `size_t`, `wchar_t` and the rest). `Target` gains what layout needs and it does not
have yet: the alignment of each real scalar type (on all four targets each is its size, but for
`long double`: 16 on both x86-64 targets and on Linux AArch64, 8 on macOS arm64, where `long
double` is `double`; a complex type has twice the size of its real type and the same
alignment), and whatever bit-field and alignment rules distinguish the targets. Those differ
even without named bit-fields: `struct { char a; int :0; char b; }` is 8 bytes aligned to 4 on
Linux AArch64 and 5 bytes aligned to 1 on the three others (measured with Clang 18), packed or
not.

A structure or union is laid out when it is completed. Layout follows the platform ABI of each
target (System V for x86-64, AAPCS64 for Linux AArch64, Apple's arm64 ABI), including
bit-fields (packing into storage units, zero-width bit-fields, unnamed bit-fields), flexible
array members, `_Alignas`, `aligned`/`packed` attributes and `#pragma pack`. An attribute acts
where it is attached, with the semantics GCC and Clang give it there: `packed` on a record
definition packs it, `packed` on a typedef of a record is ignored with a warning (both compilers
keep `typedef struct { char c; int i; } T __attribute__((packed));` 8 bytes), `aligned` on a
member raises that member's alignment, `aligned` on a typedef sets the typedef's alignment
(lowering included), `aligned` on an object sets that object's. The constraints that come with
them hold: an array of a typedef whose size is not a multiple of its alignment is an error, as in
both compilers.

Enumerations: the enumeration's compatible integer type and the types of its constants are
two things, kept apart in the representation. The constants have type `int` if the values of all of
them fit it (C11 6.7.2.2); else all of them have the enumeration's type, as in C23 (`enum E { A =
0, B = 0x100000000UL }`: both `unsigned long`; `enum F { C = -1, D = 0xffffffffU }`: both
`long`). GCC 13 and Apple clang 21 do this in every mode; Clang 18 does not (`A` and `C` are
`int`), and subc deviates from it on every target (decided by the owner, 2026-12-24: a constant
has the size of its enumeration). The compatible type: `unsigned int` when no value is negative and
all fit, `int` when all fit `int`, a larger type beyond (an extension, goal 6). Beyond 64 bits the
constants have Clang's types and values, not GCC's `__int128`.

### Declarations and expressions

Every declaration is an object of the compiler proper: variables, functions (with parameters),
typedef names, enumeration constants, tags (structure, union, enumeration with its members),
fields, `_Static_assert` declarations. Each has its name, location, type, storage class,
linkage, attributes that matter (alignment, packing, `noreturn`, the asm label; the other
attributes are parsed and dropped), its link to an earlier declaration of the same entity, and,
for an object, its initializer.

Expressions are typed trees built by sema: every node has its type and value category, and
implicit conversions are nodes of their own, so stage 2 and a code generator never redo C's
conversion rules. In stage 1 every expression the parser meets is in a declaration (array
sizes, initializers, bit-field widths, `_Static_assert`, `_Alignas`, `typeof`, prototype
bounds), and **every C11 expression form that can appear there is type-checked in full,**
with its constraints: calls (in `sizeof(f())` the arguments are checked against the prototype
though nothing is evaluated), assignment, increments, the comma operator, compound literals
(with static storage at file scope), `_Generic`, and array bounds in prototypes (`int g(int n,
int a[n])`: prototype scope, the parameter's adjustment to a pointer). Stage 2 adds nothing to
expressions but what needs a function context.

Whether an expression is a constant expression, and of which C11 6.6 category (integer,
arithmetic, address), is tracked apart from whether a value was computed. `__builtin_offsetof`
is implemented (subc's `stddef.h` and the headers use it). GNU folding (goal 6) gives a value to
some expressions that are not integer constant expressions, diagnosed as Clang does.

### Constant evaluation

Evaluation is exact for the target. Its result is one of: a value; valid but not evaluable on
this host (an error only where the value is required, saying why); not a constant; invalid.
Integers are computed in the target's widths and signedness (128 bits included), with overflow
diagnosed where C11 says it is not a constant. A floating value is computed only where the host
has a type of exactly the target's format (one exception: `_Float16`, see "Blocks and
`_Float16`"); otherwise the result is "not evaluable on this host". Floating folding on the
host saves the caller's whole floating-point environment (rounding mode, exception flags, trap
controls, and on x86 the SSE flush-to-zero and denormals-are-zero controls and the x87
precision), sets round-to-nearest with gradual
underflow, the format's precision and every floating-point exception masked, folds, and restores the environment on every exit path,
before any call back into the embedder; the code that folds is compiled so that no contraction,
excess precision or reassociation can change a result. (Folding with integer arithmetic,
independent of the host's formats, is the alternative for a later stage if the matrix of
host/target pairs that can fold `long double` proves too small: today an x86-64 host cannot fold
Linux AArch64's binary128 `long double`, and an Apple arm64 host cannot fold any other target's
`long double`.)

### Sema

The parser calls sema for every decision that needs the symbol table or the types: whether an
identifier names a type, what a declaration means, whether it agrees with earlier ones, what
an expression's type is, what a constant's value is. Sema builds the declarations and
expressions, keeps the scopes and reports diagnostics through `SourceMgr`. The parser itself
holds no knowledge of types beyond the grammar.

### The parser

Recursive descent over the token stream, one function per grammar construct of C11's Annex A
that needs one. Declarations at file scope, including function definitions: a function
definition is declared (its type, linkage, parameters), recorded as a definition, and its body
is skipped by counting braces until stage 2 (the token stream's counting, which never sees a
brace inside a pragma).

Declarations, tentative definitions and definitions are tracked apart (C11 6.9): two
definitions of one function or object are an error even when the bodies are skipped, and at the
end of the translation unit the tentative definitions are completed (6.9.2: `int a[];` becomes
`int[1]`), before the dump and the layout assertions are written. Expressions with precedence climbing for the binary operators. Error
recovery as decided above. The nesting of declarators, of parenthesized expressions and of
initializer braces is bounded by explicit limits (like the preprocessor's `PP_MAX_ARG_DEPTH`),
reported as errors, with the stack each level costs measured by unit tests in an optimized
build, as for the preprocessor.

### The driver

`-c` and a new `-fsyntax-only` (Clang's name) run the parser; `-c` produces nothing more until
there is a code generator. Two outputs for tests:

- a dump of the declarations with their types and layouts, in a stable text format for FileCheck
  tests (Clang's `-ast-dump` serves as the model, not as a format to copy);
- the layout assertions of "Testing": for every eligible type, `_Static_assert` lines for its
  `sizeof`, its `_Alignof` and the `__builtin_offsetof` of each named member that is not a
  bit-field (the assertions are compiled as preprocessed input, so they use no macro at all)
  (through access paths for members of anonymous members), and for every enumeration constant
  its value and its type (`_Generic`), written as C that the reference compiler can check.
  Eligible: file-scope tags and typedefs of complete object types. Not eligible: tags declared
  in prototype scope (not nameable afterwards), `void` and function typedefs, incomplete types;
  a flexible array member's offset is asserted but not its size.

## Testing

- **Unit tests** for the token stream, the type table (uniquing, qualifiers, typedef sugar,
  compatibility, composite types), layout (every target, bit-fields, packing, alignment),
  constant evaluation and the symbol table (scopes, shadowing, redeclarations, linkage).
- **FileCheck tests** for the diagnostics of every constraint and of error recovery, and for the
  declaration dump.
- **The header sweep, extended,** in two paths per header:
  - *Acceptance:* `subc -fsyntax-only` on the original inclusion, in the sweep's controlled
    environment (subc's directories and macros, the header a system header), reports nothing.
  - *Layout:* subc's layout assertions are appended to the header's preprocessed text (the same
    text both sides see), and the reference compiles it as preprocessed input (`-x
    cpp-output`, target and language mode pinned), so no macro, the reference's predefined ones
    included, can change the assertions. A header whose reference compilation fails before the
    assertions is an oracle failure, reported apart from a layout difference.

  This runs natively on Linux for x86-64 and, with the cross compilers, AArch64, with GCC and
  with Clang (both are run on every header; where they disagree with each other on layout,
  established by both results, the header is reported as an oracle disagreement and subc must
  match GCC; the types of enumeration constants are checked by the compilers that type them as
  C23); and
  on the Mac, through the gist channel, for arm64 and x86-64 with Apple clang.
- **Bit-fields,** which `offsetof` cannot reach: a matrix of measured fixtures per target
  (unnamed and zero-width fields, `_Bool`, enum, `__int128` and mixed base types, packed records
  and packed members, aligned members, `#pragma pack` interactions), and every header record with
  bit-fields. The bits each field occupies are established from object representations: an
  initialized object with the field all ones and one-hot values, the others zero, emitted as data
  by the compiler (for GCC on the cross target, the assembler output's initializer, so nothing
  has to run; natively, also by running it), compared on the field's bits only (padding is not
  assumed zero). Both GCC and Clang are measured on Linux; Apple clang on the Mac.
- **Benchmarks** as for the preprocessor, and `-fsyntax-only` on the include benchmark against
  Clang's.

## The build order

Stage 1 is built in parts, each with its own plan and reviews, each leaving the tree working and
tested. A part is a milestone: it lands as one commit when it is small, and as several
independently reviewed, green commits when it holds separable layers (parts 3, 5 and 6 at
least: types apart from layout; the symbol table apart from the declaration parser; expression
semantics apart from initializers). Every recursive parser gets its nesting limit and its stack
measurement in the commit that introduces it.

1. **Literal tokens.** The lexer makes C11's prefixed literals single tokens (`u8"…"`, `u"…"`,
   `U"…"`, `L"…"`, `u'…'`, `U'…'`, `L'…'`); the literal layer decodes them for the target's
   `wchar_t`, `char16_t` and `char32_t`. `-E` prints them unchanged; the driver's token check
   (`-c` today) decodes them; `#if` evaluates wide and UTF character constants with the target's
   types (the preprocessor learns the signedness and size of `wchar_t`).
2. **The token stream.** Keywords (with the identifier's record in the compiler proper's slot of
   `UniqString`), literal concatenation and conversion, pragma runs consumed whole with
   `#pragma pack` handed on, lookahead, bracket depth. The compiler proper's slot of `UniqString`
   with its claim and release, and a test that two compilations alive in one process do not
   interfere; the declaration chains are forward-declared pointers until part 5. The driver's
   `-c` and a new `-fsyntax-only` run the token stream to the end of the file, reporting what the
   token layer reports (what `-c` reports today, plus concatenation); `--debug` prints the token
   stream's tokens, and the tests that pin its output are updated in this part.
3. **Types and layout.** The type table (unique types, qualifier bits, typedef sugar and the
   attributed types that change layout), every C11 type of goal 1 with `__int128` and
   `__builtin_va_list`, compatibility and composite types, and layout for the four targets
   (bit-fields, flexible arrays, `_Alignas`, `aligned`, `packed`, `#pragma pack`), tested by unit
   tests against the measured fixture matrix; attributed types are tested by constructing them
   directly. No parser yet.
4. **Constant evaluation.** Integer evaluation in the target's widths (128 bits included), the
   floating folding of "Constant evaluation" with its environment control, and the outcomes, as
   a module on typed values and operators, tested by unit tests without parsing source.
5. **Declarations.** The symbol table and scopes, sema for declarations, and the parser for
   declaration specifiers, declarators, structures, unions, enumerations, typedefs, attributes,
   asm labels, `_Static_assert`, function definitions with skipped bodies, error recovery. The
   expression parser and the typed expression nodes start here, in their final form, with a
   subset of the grammar: literals, enumeration constants, the unary, binary and conditional
   operators on integers, casts to integer types, `sizeof` and `_Alignof` of a type or of an
   expression of that subset. The subset is accepted wherever a declaration takes an expression
   (array sizes, bit-field widths, enumerator values, `_Static_assert`, `_Alignas`, attribute
   arguments); every other expression form (identifiers of objects and functions, prototype
   bounds that are not constants, expression `typeof`, initializers) is reported as not yet
   supported, with one fixed diagnostic. **The driver cuts over here:** `-c` and `-fsyntax-only`
   parse; the FileCheck tests that run bare tokens through `-c` (`float-constants`, `bad_escape`
   and the like) move to `-E` when they test preprocessing, and keep their decoding coverage
   through valid declarations or a test-only token-stream harness, in the same commit.
6. **Expressions and initializers.** Part 5's expression parser extended to the whole grammar
   with full type checking (goal 5 and "Declarations and expressions"), constant expressions in
   every category, GNU folding, prototype bounds, expression `typeof`, initializers of every
   form, compound literals, `_Generic`.
7. **The translation unit.** Definitions and tentative definitions, their finalization, the
   extension table with `-pedantic` and `-pedantic-errors`, the declaration dump and the layout
   assertions.
8. **The finish line.** The sweep's two new paths and the bit-field oracle, the corpus per
   target, and whatever the corpus finds, on Linux and on the Mac; the benchmarks against Clang.

## What stage 2 adds

Statements and function bodies, labels and their scope, `__func__` and the rest of what needs a
function context, the evaluation of variable length arrays in blocks, K&R function definitions,
and subc's own sources as the corpus. The GNU extensions that
programs and the bodies of the SDK's inline functions need, case by case.

## Calls made by the author

- The FileCheck tests that run the driver in its default `-c` mode today (it only checks
  tokens) are moved to `-E` or to `-fsyntax-only`, whichever keeps what they test, when `-c`
  starts parsing; none is deleted.
- An attribute or a pragma that can change layout and that subc does not implement (for
  example `ms_struct`, `#pragma ms_struct`, `__attribute__((mode))` on a type it cannot
  represent) is an error, not ignored: an ignored one would give a silent wrong layout.
- A floating constant whose value the host cannot compute in the target's format (see
  "Constant evaluation") is not folded; that is an error only where its value is required.
- Floating folding uses the host's arithmetic under a fully controlled environment rather than
  integer arithmetic (smaller; the embedding rules allow a temporary change that is restored).
- Stage 1 type-checks all expressions that can appear in declarations, which moves most of what
  was to be stage 2's expression work into stage 1 (the review showed that deferring it accepts
  invalid declarations and rejects valid ones).

## Left to the builder

- The names and the split of the modules and files (within the size guideline), the memory
  layout of declarations and expression nodes, and the exact form of the dump.
- The option names of the two test outputs.
- How attributes are represented, as long as the ones listed above reach layout and the code
  generator later.
- Whether to stop after a number of errors (Clang stops after 20 by default).
- The precise bit-field rules per target, measured against the reference compilers with the
  matrix of "Testing".
