# CLAUDE.md

**subc** is a C11 compiler written in C, intended to eventually compile itself. So far its
preprocessor reads the system headers of Linux and of macOS as a plain C11 compiler (on macOS it
says it is GCC 4.2.1 and answers "no" to every `__has_feature`); its parser takes all of C11:
declarations (records, enumerations, atomic types, attributes, `_Static_assert`, initializers, K&R
definitions, arrays of variable length), statements and the whole expression grammar, as typed trees
(Clang's builtins, constant expressions, static initializers), with Clang's diagnostics and what it
leaves of an expression or a statement with an error. Of GNU C, `asm`, statement expressions, ranges
of `case`, `&&label` and the `goto` to it, `__label__` and the attributes `naked` and `musttail` are
`not supported yet` (an error); of Clang's warnings that are on by default, those about format
strings, the arguments of library calls (`memset`, `abs`, `free`, buffer sizes), packed members and
the alignment of arguments are missing (dz 01a2ce03-5d6f has the list). No code is generated.

## Working directory

**Never `cd`.** Stay in the project root and use relative paths for everything. In the rare case
a directory change is unavoidable, use a subshell: `(cd dir && command)`.

## Commands

```bash
# Configure (once)
cmake -S . -B cmake-build-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug

# Build everything, including tests
cmake --build cmake-build-debug

# Run all tests / one test (names are in tests/unit/CMakeLists.txt and tests/CMakeLists.txt)
ctest --test-dir cmake-build-debug --output-on-failure
ctest --test-dir cmake-build-debug -R rbtree

# Unit test runner directly (argument is a substring match)
./cmake-build-debug/tests/unit/all_tests [--list | <pattern>]

# FileCheck tests directly
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck

# Install bin/subc and its own headers, lib/subc/include, under <dir>
cmake --install cmake-build-debug --prefix <dir>

# Compiler driver
./cmake-build-debug/src/subc [-c | -E | -fsyntax-only] [-dM] [-D<macro>[=<value>]] [-U<macro>] \
    [-I<dir>] [-iquote <dir>] [-isystem <dir>] [-idirafter <dir>] [-Wsystem-headers] \
    [-nostdinc] [-nostdlibinc] [--sysroot=<dir>] [-isysroot <dir>] [-resource-dir <dir>] \
    [--target=<name>] [-mmacosx-version-min=<version>] [-undef] [-pedantic] [-pedantic-errors] \
    [-w] [-ferror-limit=<n>] [-v] [--debug] <source-file>
# Test-only, hidden (not in --help): with -Xsubc-token-stream, -c and -fsyntax-only run the
# token stream alone to the end of the file, without the parser (FileCheck tests of the token
# stream's diagnostics on bare tokens use it).
# Test-only, hidden too: with -Xsubc-dump-decls, -c and -fsyntax-only write the dump of the
# file-scope declarations (the format is in src/DeclDump.h) to stdout after the parse, even after
# errors, with the bodies of functions. With -Xsubc-dump-trees, they write the typed trees of the
# declarations and the bodies, a line for each node, named as in Clang's AST (the format is in
# src/TreeDump.h), after that dump if both are given, nothing after an error. With
# -Xsubc-layout-asserts, they write the layout
# assertions (src/LayoutAssert.h: `_Static_assert`s on the layout of each type, the value and type
# of each enumeration constant and the types of members and typedef names, and each object and
# function declared once more, for a reference compiler to check after the preprocessed text) to
# stdout after the parse, nothing after an error. With -Xsubc-bit-field-objects, they write the
# bit-field objects (src/LayoutAssert.h too: constant objects of each named bit-field, with all its
# bits and with each one set, for a reference compiler to compile), after the assertions if both
# are given.

# Sweep the system headers: compare `subc -E` with a reference compiler on each header of the
# C library and the kernel (not part of ctest; the script's own tests are, as `sweep_script`,
# `sweep_parse_script` and `sweep_inventory_script`).
# `--native` runs subc with nothing but `-E`: its own macros and directories, which the
# reference gets too (the directories from `subc -E -v`); `--cc clang` works too. For AArch64:
# `--subc-arg=--target=aarch64-linux-gnu --cc aarch64-linux-gnu-gcc` (or `--cc "clang
# --target=aarch64-linux-gnu"`). Instead of `--native`, `--dir` (repeated) and one of
# `--predef-from-subc`, `--predef-from-cc` or `--predef FILE` give the directories and the
# macros explicitly (`--predef-from-cc` not with Clang: it does not define `__WCHAR_MIN__`, and
# glibc's `wchar.h` then needs a wide character constant in `#if`); `--scan` limits the
# directories swept, `--glob` the names (`**` recurses), `--exclude` (repeated, same syntax)
# leaves names out. In every mode the reference is told to answer 0 to the feature tests
# (`__has_feature`, `__has_builtin`, ...), as subc answers "no".
python3 -B utils/sweep-system-headers.py --subc cmake-build-debug/src/subc --native --cc gcc \
    --promised utils/sweep-promised.txt --expected utils/sweep-expected.txt

# Sweep the macOS SDK, on a Mac: every header of the SDK but the C++ ones, with its own lists.
# For x86-64: `--subc-arg=--target=x86_64-apple-macos --cc "cc -arch x86_64"`.
python3 -B utils/sweep-system-headers.py --subc cmake-build-debug/src/subc --native --cc cc \
    --glob '**/*.h' --exclude 'c++/**' \
    --promised utils/sweep-promised-macos.txt --expected utils/sweep-expected-macos.txt

# The same sweeps with the parser: `--parse` makes subc parse each header that is `same`, and the
# reference compilers check the sizes, offsets, bit-fields, enumeration constants and declared
# types it gives it, and that nothing is left out. A Linux target needs GCC (`--cc`) and Clang
# (`--parse-cc`), a macOS one Clang alone. To each of the four sweeps above add:
#   x86-64 Linux    --parse --parse-cc clang --rejected utils/sweep-rejected.txt
#                   --refused utils/sweep-refused.txt --differing utils/sweep-differing.txt
#   AArch64 Linux   --parse --parse-cc "clang --target=aarch64-linux-gnu"
#                   --rejected utils/sweep-rejected.txt --refused utils/sweep-refused.txt
#                   --differing utils/sweep-differing.txt (with `--cc aarch64-linux-gnu-gcc`)
#   macOS, both     --parse --rejected utils/sweep-rejected-macos.txt
#                   --refused utils/sweep-refused-macos.txt
#                   --differing utils/sweep-differing-macos.txt
# The first list has the headers that a reference rejects, with the first error, per target and
# compiler version, and the totals of the run (the lines with `*`): fewer clean headers, assertions
# or bit-fields fail. With `--write-rejected FILE` in the place of `--rejected FILE` a run in which
# nothing else fails writes its lines of FILE anew, but for those of headers that exist and that
# it did not sweep. The second list has the headers that subc refuses for a form of GNU C it does
# not support yet, with its first error: one that is not in it fails, and so does one that is and
# is not refused any more. `--write-refused FILE` in the place of `--refused FILE` writes it,
# together with `--write-rejected`, as the totals change with it. With `--native` the reference
# (GCC, Clang on macOS) also checks the sizes, offsets and constants after its own reading of each
# clean header, with its own macros (`__GNUC__`): the third list has the assertions known to fail
# there, each with its cause, written by hand; another one fails, and so does one that fails nowhere
# any more. The totals have how many assertions that check covered, and how many it left out, as
# what they are about is not there: fewer, or more left out, fail; a line without the two numbers
# is not judged on them. A run of some of the headers (`--glob`, `--scan`) needs `--partial`: its
# totals are neither judged nor written.
# `--keep DIR` keeps what was compiled for a header that fails; `-v` also names the members that
# nothing can name, which are not checked.
python3 -B utils/sweep-system-headers.py --subc cmake-build-debug/src/subc --native --cc gcc \
    --promised utils/sweep-promised.txt --expected utils/sweep-expected.txt \
    --parse --parse-cc clang --rejected utils/sweep-rejected.txt \
    --refused utils/sweep-refused.txt --differing utils/sweep-differing.txt

# Compare subc's typed trees with Clang's (LLVM's 18 or 23, or Apple's 21, which is another one than
# LLVM's 21 and has rules of its own; status 77 with another one), node by node:
# every declaration of the file scope and every function body (its tests, with captured trees, are
# in ctest, as `compare_trees_script`). What is meant to differ is a rule of utils/tree_rules.py,
# and is counted; so is what one of the two outputs does not have. `-v` reports every difference and
# not the first of each declaration, `--keep DIR` keeps the preprocessed text and subc's trees,
# `--target` (repeated) names other targets (for macOS on Linux set SDKROOT,
# tests/filecheck/Inputs/macos-bare-sdk will do). `--list FILE` has the inputs, a line each, with
# `targets=`, `clang=` (versions, `apple-21` for Apple's) and `refuses=clang:"TEXT"` (or `subc:`), a
# compiler that must refuse it and a part of its first message; `--expected FILE` has what a run
# over them compares, the uses of each rule and what was not compared, exactly; `--floor FILE` with
# `--own DIR` what is compared at least of the files in DIR, and the kinds of what was not;
# `--write-expected FILE` writes either, if nothing else fails. An input, or a target, of which
# nothing is compared fails.
python3 -B utils/compare-trees.py --subc cmake-build-debug/src/subc --cc clang \
    -I src -I external/hashmap --own src 'src/*.c'
# In ctest: `trees_inputs`, the list tests/trees/inputs.txt on the four targets, with each known
# version of Clang among several `--cc` (`--every-cc`), and `trees_own_sources`, src/*.c, with the
# first known one; skipped (status 77) without one. `--exclude PATTERN` leaves inputs out. With
# `--own DIR` only the declarations in DIR are judged and recorded (by the names in the line
# markers: after a `#line` with another name a declaration is one of that file): what is found in
# other files, the host's headers, is printed as "in other files" and fails only if nothing could be
# compared (a body missing, nodes left out, output cut off, an unknown form). A changed input, dump
# or rule changes the numbers of tests/trees/expected.txt: write them anew with both Clangs (18,
# 23), and on a Mac with Apple's. Those of own.txt are the least; write it anew, once with each
# Clang, when the sources use a rule or have a kind of what is not compared that is new, or after
# they have shrunk. A run writes the lines of its compilers and targets alone (`apple-clang-21` is
# Apple's) and leaves the others as they are; one that has none recorded fails. The numbers of
# expected.txt are the same whatever `long double` the host has.
SDKROOT=$PWD/tests/filecheck/Inputs/macos-bare-sdk python3 -B utils/compare-trees.py \
    --subc cmake-build-debug/src/subc --cc clang --cc clang-23 --every-cc \
    --target x86_64-linux-gnu --target aarch64-linux-gnu \
    --target arm64-apple-macos --target x86_64-apple-macos \
    --list tests/trees/inputs.txt --write-expected tests/trees/expected.txt
python3 -B utils/compare-trees.py --subc cmake-build-debug/src/subc --cc clang \
    --target x86_64-linux-gnu --target aarch64-linux-gnu -I external/hashmap --own src \
    --exclude 'src/*.templ.c' 'src/*.c' --write-expected tests/trees/own.txt
# The same on a Mac, whose `cc` is Apple's; the second one on an arm64 one alone.
python3 -B utils/compare-trees.py --subc cmake-build-debug/src/subc --cc cc --every-cc \
    --target arm64-apple-macos --target x86_64-apple-macos \
    --list tests/trees/inputs.txt --write-expected tests/trees/expected.txt
python3 -B utils/compare-trees.py --subc cmake-build-debug/src/subc --cc cc -I external/hashmap \
    --own src --exclude 'src/*.templ.c' 'src/*.c' --write-expected tests/trees/own.txt

# Write the captured trees of tests/trees/captured anew, after a change of the dump or of a C file
# there (CLANG23 is a clang of LLVM 23). It does not write apple.clang-apple-21.json, a part of what
# Apple's wrote on a Mac; vla_folded.clang-apple-21.json is made with LLVM's (the script says how).
python3 -B tests/trees/fake_tree_tools.py --capture tests/trees/captured \
    --subc cmake-build-debug/src/subc --clang clang CLANG23

# Measure the layout fixtures with GCC and Clang and regenerate their expectations (x86-64
# Linux only: needs gcc, aarch64-linux-gnu-gcc and clang; not part of ctest; its tests, with a
# fake compiler, are, as `measure_script`). It writes nothing if anything fails. `--only NAME...`
# measures some fixtures (not with `--expect`), `--c NAME` prints one fixture's C, `--md`/`--json`
# write the report and the raw results.
python3 -B utils/measure-layout.py tests/layout/fixtures.txt --expect tests/layout/expected.txt

# Measure the constant cases with Clang 18 on the four targets and regenerate their expectations
# (needs `clang` 18; not part of ctest; its tests, with a fake compiler, are, as
# `measure_consteval_script`). It writes nothing if anything fails. `--selftest` checks a few
# known results with the real Clang: run it before committing a new expected.txt. `--only
# NAME...` measures some cases (not with `--expect`), `--c NAME` prints one case's C. The end of
# cases.txt, from its `# Generated by: ... --generate` line, is the output of `--generate 1 2700`;
# just before it is the output of `--generate-mixed 1 300` (one real operand of a complex
# operator), and a blank line.
python3 -B utils/measure-consteval.py --selftest
python3 -B utils/measure-consteval.py tests/consteval/cases.txt \
    --expect tests/consteval/expected.txt

# Regenerate src/builtins.def from Clang 18's Builtins.def (fetched from llvm-project at the tag
# the script names, or `--def FILE`); never edit builtins.def by hand
python3 -B utils/gen-builtins.py

# Format modified/staged files (-a: all files, -i: interactive, -f: last commit)
./utils/format.sh

# Templates: check that generated files are up to date / regenerate them
cmake --build cmake-build-debug --target validate-templates
cmake --build cmake-build-debug --target gen-templates
```

## Rules

- Follow [`doc/CodingStyle.md`](doc/CodingStyle.md); it is the single source of truth for style,
  naming and doc-comments.
- Code must be plain C that subc itself will eventually be able to compile.
- `c99core` may be embedded in another process: never depend on process-wide or thread state it
  does not own (locale, signal handlers, floating-point environment, working directory,
  environment variables), and never assume nobody else changes it. If such state must be changed
  temporarily, restore it.
- The build uses `-Wall -Wextra -Werror`; zero warnings.
- Prefer source files under ~1000 lines; this is a guideline, not a hard limit (see
  `doc/CodingStyle.md`).
- All sources and headers live in `src/` (test-only code in `tests/unit/`), except the headers
  subc ships, in `lib/include/`: a new one must be added to `SUBC_OWN_HEADERS` in
  `src/CMakeLists.txt` to be copied and installed.
- Allocate with `xmalloc`/`xcalloc`/`xrealloc`/`xstrdup` (they abort on failure, never return
  NULL); never call `malloc` directly and never check allocation results.
- Object-like APIs take a pointer to caller-provided storage: `Type_init(Type *, ...)` and
  `Type_done(Type *)`, rather than returning heap-allocated objects.
- Private struct fields have a trailing underscore (`curFrame_`).
- Write unit tests alongside new functionality.
- No host `__int128` anywhere: 128-bit integers are `Int128`. Host floating arithmetic only in
  `src/ConstFloatHost.c` (and the literal parse in `src/ParseHostFloat.c`); everything else
  handles floating values as decoded integers (`ConstFloat`).
- The calling thread's floating-point environment and `errno` are changed only through
  `FloatEnv` (`FloatEnv_enter()`, `FloatEnv_leave()`), always restored before returning, with
  nothing reported or called back in between.

## Layout

- `src/` - two static libraries and the driver. `c99core` is the compiler proper, with `Target`
  (the description of a target machine and its predefined macros), `PPLex` (the lexer) and `PP` (the
  preprocessor, `PP.c` and the other `PP*.c`, `PPInternal.h` what they share; the token kinds are
  listed in `TokenKinds.def` and `pp-kw.def`, its macros in `pp-builtin.def`), `SourceMgr`,
  `SourceBuffer` and `Terminal` (the sources and the diagnostics about them; `SourceMgrExpansion.c`
  locations in macro expansions, `SourceMgrInternal.h` what `SourceMgr.c` shares with it),
  `ParseHostInt` and
  `ParseString` (the values of integer constants, strings and characters),
  `IdentTable` (the compiler
  proper's record of each identifier, and the keywords, listed in `c-kw.def`) and `TokenStream`
  (the C tokens between the preprocessor and the parser: keywords, converted constants, joined
  strings, `#pragma pack` as a token), `Type` (the `TypeTable` of a compilation: unique types,
  typedef sugar, sizes and alignments; `TypeCompat.c` compatible (also but for their qualifiers) and
  composite types, and the type an argument is converted to,
  `TypeAtomic.c` the atomic types,
  `TypeNoReturn.c` the type that the attribute `noreturn` makes of one with a function type under
  pointers and arrays (it is part of a function type; `_Noreturn` is `Decl::noreturn`),
  `TypeSize.c` complete types, sizes and alignments,
  `TypePrint.c` the spellings of Clang's diagnostics, `RecordLayout.c` the layout of records and
  enumerations, GCC's on Linux and Clang's on macOS, `TypeArith.c` the integer promotions and the
  usual arithmetic conversions, `TypeBuiltin.c` the built-in typedefs `__builtin_va_list` of the
  target's shape, `__int128_t` and `__uint128_t`, `TypeInternal.h` the representation they
  share), `PragmaPack` (the `#pragma pack` value and stack), `Int128` (128-bit integers, and the
  256-bit exact results of their operations), `ConstValue` (typed constant values and the
  operators of C on them, exact for the target, each reporting the problem Clang's evaluator
  notes, gathered by `ConstEvalState`; `ConstComplex.c` the complex values, `ConstFloat.c`
  (declared in `ConstFloat.h`) the floating values, decoded into integers in the target's formats
  (`ConstFloat`), `ConstAddress.c` (`ConstAddress.h`) the address constants as Clang's evaluator
  has them (a base, perhaps a member of an object that is not known, an offset, the path of members
  and elements to the subobject), their arithmetic and comparisons, `ConstFormat.c` their texts in
  Clang's diagnostics, `ConstValueInternal.h` what they share; a value of a format the host has no
  type of is unknown: valid, not computed, except binary16 (`_Float16`), computed exactly through
  binary32 and rounded once in integer code), `ConstFloatHost` (the host's floating arithmetic
  on decoded values, a translation unit compiled apart, without contraction, LTO or fast-math),
  `FloatEnv` (a floating-point environment of subc's own around each host operation, the
  caller's and `errno` restored after it) and `ParseHostFloat` (floating literals in the target's
  format: hexadecimal ones exactly in integer code, decimal ones by the C library's `strto*_l`
  where the host has the format), `Attr` (the GNU attribute names Clang 18 knows, listed in
  `attrs.def` with what subc does with each, what it can be on and its arguments; the parsed
  attributes of a declaration or a statement, with all their arguments: these and their strings are
  the compilation's, but of the expressions only that of `aligned` or `_Alignas`; every other is
  gone after its external declaration), `Decl` (with where the prototype of a function is
  from, `PrototypeOrigin`), `Scope` and `Sema` (the declarations, the scopes, and the semantic layer
  the parser calls. Two arenas: `Sema::alloc` is the compilation's; `Sema::cur` is where
  expressions, initializers and statements go, during a translation unit one that is reset after
  every external declaration: what a declaration, a type or an attribute keeps is parsed between two
  `Sema_setArena()` calls, and a new allocation in sema must choose one. Only a sanitizer build
  finds every use of what `BumpAlloc_reset()` gave back; `test_sema_arena.c`, `decl-arena.check.c`
  and `decl-arena-attributes.check.c` test that. `SemaDeclSpec.c` (declared, as `SemaType.c`, in
  `SemaDeclSpec.h`) the declaration specifiers and their types, `SemaType.c` the declarators to
  types, `SemaQual.c`
  (`SemaQual.h`) qualified and atomic types as declarations make them, `SemaDecl.c` the
  declarations declarators make, the constraints on their specifiers, and what a declaration makes
  of a variably modified type (kept, folded, an error), `SemaRedecl.c` the
  declarations in their scopes, at file scope and in blocks, and the rules for redeclaring one
  (linkage, the declarations of closed blocks, composite types), `SemaRedeclFunction.c` those for
  functions, K&R definitions after a prototype and overload sets, `SemaRedeclInternal.h` what the
  two share, `SemaBlockDecl.c` the declaration of a `for`, and what is forgotten with a body,
  `SemaFunction.c` (`SemaFunction.h`) the checks of `main` and of the parameters of a function
  definition, the start and the end of a body, and Clang's warnings if control comes to that end
  and must not, `SemaUse.c` the uses of functions and objects,
  and Clang's warnings about functions used and not defined, `SemaAvailability.c`
  (`SemaAvailability.h`) the uses of deprecated and unavailable declarations, which wait until the
  declaration they are in is made (each new place that parses a declaration needs a `DeclUses`),
  `SemaAttr.c` what attributes give
  declarations, `SemaAttrCheck.c` what any of them can be on and the number of their arguments,
  `SemaAttrEntity.c` those that say how an object or a function is linked, called or generated
  (`alias`, `section`, `weak`, `cleanup`, `pure`), `SemaAttrCall.c` `nonnull` and `sentinel`, kept
  as numbers, and what a later declaration has of them and of `returns_nonnull` from the earlier
  ones, `SemaAttrTag.c` those of structures, unions and enumerations, `SemaAttrStmt.c` those of
  statements, `SemaAttrInternal.h` what they share,
  `SemaTag.c` tags, `SemaField.c` the members of structures and unions and their
  layout at the closing brace, `SemaEnum.c` enumeration constants and their types, and the bits of
  one with `flag_enum`,
  `SemaTagInternal.h` the frame of a definition that the parts of sema share,
  `SemaStaticAssert.c` `_Static_assert`; the statements: `Stmt` (`Stmt.h`, `Stmt.c`: the statements
  of a body, nodes sized by kind in the arena of expressions, and the walk over them without
  recursion), `SemaStmt.c` (`SemaStmt.h`) the end of a full expression, used or not, conditions,
  `return`, `break` and `continue`, `SemaReturnAddress.c` Clang's warning about the address of a
  local object returned, also through the initializers of constant locals (`Decl::u.var.addresses`,
  found once, when such an object is declared), `SemaStmtWarn.c` Clang's warnings about how a
  statement is written: an assignment as a condition, `==` in extra parentheses, a `;` as a body
  on the line of the `)`, a dangling `else`, a `switch` on a truth value (all given at once),
  `SemaSwitch.c` what a `switch` selects by, the constants of its `case`s, those there twice, and
  Clang's warnings about
  those that do not go with it and the constants of an enumeration without one (all given at once),
  `SemaLabel.c` the labels of a function body, which are in no scope (`Ident::label`), `SemaJump.c`
  the jumps of a body into the scope of an object or a typedef name of variably modified type, or of
  an object with `cleanup` (each new kind of statement needs its place there), `SemaFlow.c`
  (`SemaFlow.h`) what control comes to in a body, as Clang's graph of it (its CFG) has it, in one
  walk in the order of execution (each new kind of statement or expression needs its place there
  too; behind one way out of a condition that is a constant subc does not know nothing counts as
  reached), `FlowPoints.c` (`FlowPoints.h`) the points of that graph and the ways between them,
  `SemaFlowCond.c` what a condition is known to be before it runs (Clang's tryEvaluateBool()),
  `SemaFallthrough.c` whether a label of a `switch` follows each annotation `fallthrough` (each new
  kind of statement needs its place there too); the expressions, as typed
  trees of `Expr` (`Expr.h`, `Expr.c`, nodes sized by kind in the arena, implicit conversions as
  nodes; `ExprPrint.c` prints them as Clang's StmtPrinter, for diagnostics and type spellings):
  `SemaExpr.c` (declared in `SemaExpr.h`) literals and unary operators, `SemaExprTrait.c` `sizeof`
  and `_Alignof`, and Clang's warnings about the `sizeof` of an array that is a pointer and about
  one `sizeof` divided by another,
  `SemaExprBinary.c` the binary operators, `SemaExprCond.c` the conditional operator,
  `SemaExprRef.c` identifiers, string literals, subscripts, members, `&`, `*`, `++`, `--`,
  `SemaExprCall.c` calls, `SemaCallWarn.c` Clang's warnings by what a function says of its
  arguments and its value (`nonnull`, `returns_nonnull`, `sentinel`, `[static N]`), and about
  comparing what is never null, `SemaOverload.c` `overloadable` sets, `SemaExprAssign.c` the one
  assignment conversion of `=`, initializers and arguments, `SemaExprLvalue.c` modifiable lvalues,
  `SemaConvert.c` casts and the conversions of operands, `SemaExprConv.c` Clang's warnings about
  converted values and array bounds, and its error for an operand of `?:` that is an incomplete
  structure or union (at the end of the full expression), `SemaExprWarn.c` Clang's warnings about
  operators and the null pointers they read or write through,
  `SemaCompareWarn.c` those about comparisons that are always true or false, and whether two
  operands are the same,
  `SemaUnused.c` Clang's warnings about a value that nothing uses, of a statement or of the left
  operand of a comma (whether an expression is worth one is a flag of its node,
  `EXPR_FLAG_UNUSED_QUIET`: a new kind of expression needs its place there),
  `SemaSequence.c` those about an object that a full expression modifies twice, or modifies and
  uses, with no sequence point between (Clang's SequenceChecker; only an expression with
  `EXPR_FLAG_MODIFIES` is walked: a new kind of expression needs its place in the walk, and in
  `inheritedFlags()` of `SemaExpr.c`),
  `SemaSideEffects.c` the search for side effects (Clang's HasSideEffects()), `SemaWaiting.c`
  (`SemaContext.h`) how the expression being parsed is evaluated, as Clang's evaluation contexts,
  the warnings about what a function does when it runs, which wait for the closing brace of its body
  and are given there but for those about what control never comes to (`SemaFlow.h`; all of them
  after an error), and what Clang gives when it builds the operand of a `sizeof` or `typeof` a
  second time (a warning given at once is repeated only if it goes through `Sema_reportRepeated()`),
  `SemaRecovery.c` the nodes of expressions with an error (Clang's RecoveryExpr) and
  operators over an operand that is not checked, `SemaTypo.c` Clang's typo correction, and that of
  the name a statement starts with, `SemaBuiltin.c` the builtins sema folds or checks, `_Generic`,
  `__builtin_choose_expr`, `__builtin_offsetof`, `SemaBuiltinTable.c` the table of Clang 18's
  builtin functions (`builtins.def`, generated by `utils/gen-builtins.py`) and their implicit
  declarations, `SemaBuiltinAtomic.c` the atomic and other type-checked builtins,
  `SemaExprInternal.h` what they share, `SemaBuiltinInternal.h` the builtin functions, for the files
  that call, fold or declare them; the constant evaluator: `SemaConst.c` the walk (Clang's
  CheckICE() and values, no recursion), `SemaConstUnknown.c` whether a node has a value at all,
  where one this host cannot compute decides it, and whether one goes by the size of an array whose
  bound subc does not compute (`ARRAY_BOUND_NOT_COMPUTED`, in `Type.h`: a variable array but for
  the warnings), `SemaConstAddress.c` lvalues and addresses,
  `SemaConstRead.c` the reads of constant objects, compound literals and strings (the initializer of
  a compound literal is evaluated once in each `ConstMode`, as Clang evaluates it with what reads
  it),
  `SemaConstBuiltin.c` the builtin calls the evaluator folds (bit operations, `fabs`, `fmax`, the
  classifications, `strcmp`, `memcmp`, the alignment builtins of addresses, the lock-free builtins),
  `SemaConstObjectSize.c` `__builtin_object_size` (Clang's tryEvaluateBuiltinObjectSize()), and the
  table of the functions that Clang folds and subc does not, with the arguments it folds each with:
  one that is folded from now on is to leave it,
  `SemaConstMemo.c` what the evaluations for warnings, and Sema_isIntegerConstantExpr(), remember of
  the nodes, each apart, until the arena of
  expressions is reset, `SemaConstCheck.c` each declaration context, the values warnings go by
  (Sema_foldForWarning(), Sema_evaluateForWarning(): a new warning about a value asks these, not
  Sema_foldConstant(), which is for where a constant is required; one about what is no constant
  asks Sema_hasUnknownValue() too) and the overflow warnings,
  `SemaConstStatic.c` static
  initializers (Clang's isConstantInitializer()) and the values of constant objects,
  `SemaConstInit.c` the values of the nodes of an initializer, and what is left of an expression
  whose value later items with elided braces update, `SemaConstType.c` alignments and variably
  modified types folded, `SemaConstInternal.h` what they share; the initializers: `Init` (`Init.h`,
  `Init.c`: the lists as written, and the typed initializer tree), `SemaInit.c` declarations'
  initializers, strings into arrays, compound literals, `SemaInitList.c` the check of a
  brace-enclosed list (Clang's InitListChecker: brace elision, overrides, GNU ranges),
  `SemaInitDesig.c` designators, `SemaInitUnion.c` the member a list initializes in a union, and
  what is gone when it changes, `SemaInitInternal.h` what they share), `Tree` (`Tree.h`, `Tree.c`:
  the children of each node of a body, an expression, an initializer or a declaration, in the order
  of the source, with what each is to its parent (a part, never evaluated, not chosen), the one
  place to add those of a new kind to; the walk over them without recursion, and the bounds in a
  type as written. `SemaConst.c`, `SemaExprConv.c`, `SemaFlow.c`, `ExprPrint.c`, `InitDump.c` and
  `Init_release()` have lists of their own, and say why), `DeclDump` (the text dump of the
  file-scope declarations with their layouts and initializers and what their types evaluate
  (`bound`, `typeof`), a test output of the driver; `InitDump.c` its initializers, `StmtDump` its
  function bodies, `DeclDumpInternal.h` what `DeclDump.c` and `InitDump.c` share), `TreeDump` (the
  trees of the
  bodies and the declarations as text, a line for each node, for a comparison with Clang's JSON
  AST, a test output of the driver; `TreeDump.h` documents the format, which a script reads: change
  both together; `TreeDump.c` the walk, statements and initializers, `TreeDumpDecl.c` declarations
  and attributes, `TreeDumpExpr.c` expressions, `TreeDumpInternal.h` what they share),
  `LayoutAssert` (the assertions
  on the layouts and the declared types of the translation unit, for a reference compiler, and its
  bit-field objects, two test outputs of the driver), `DiagRecorder` (a `SourceMgr` observer that
  records diagnostics and reports them again, for the elements of a GNU range, with the warnings
  and the uses that wait among them, each kind apart) and `Parser`
  (recursive descent over the token stream:
  `Parser.c` the one consumption function, `#pragma pack` applied where Clang applies it, the
  bracket limit per kind and skipping, `ParseDecl.c` declaration specifiers, `ParseDeclarator.c`
  declarators and type names, `ParseDeclarationList.c` the declaration list of a K&R definition,
  `ParseAttr.c` GNU attribute lists and asm labels, `ParseTag.c` structure, union and enumeration
  specifiers and their bodies, `ParseDeclaration.c` declarations at file scope, in blocks and in
  `for`, and Clang's recovery after a declarator, `ParseExternal.c` external declarations, after
  each of which the brackets an error left open are forgotten, `ParseBody.c` the loop over the
  statements of a function body and the stack of those that wait for the one in them (only `{`
  recurses), `ParseStmt.c` expression statements, `if`, loops and jumps, `ParseStmtDecl.c`
  declarations and attributes in a body and the first name of a statement, `ParseLabel.c` `switch`,
  `case`, `default`, labels and `goto`, `ParseStmtInternal.h` what these four share, `ParseInit.c`
  initializers and compound literals, `ParseExpr.c` expressions by precedence climbing,
  `ParsePostfix.c` primary and postfix expressions and the keyword builtins, `ParserInternal.h`
  what they share). The rest of `c99core` is general: memory (`BumpAlloc`, `FixedSizePool`,
  `GrowableBuffer`), containers (`RBTree`, `StringTable`, `VarSizeFifo`, `VarSizeVector`, the
  generated ones, `TypedPtrVector.h`, the hash keys `StringRefKey` and `UintptrKey.h`), texts
  (`BufferZ`, `FileReader`, `StringBuffer`, `StringRef`), `Algo` (binary search), `HostTypes.h` and
  `CompilerSupport.h`.
  Each `UniqString` of the string table has two user slots: slot
  0 (`PP_IDENT_SLOT`) is claimed by the preprocessor for the macro definitions, slot 1
  (`IDENT_TABLE_SLOT`) by the identifier table for its records. `SourceMgr` gives each warning
  Clang's kind, listed in `warnings.def` (on by default, off by default, extension warning,
  extension, default error: what `-pedantic`, `-pedantic-errors`, `-w` and `__extension__` make
  of it), and silences every diagnostic after a fatal error, such as the one that replaces the
  error past the error limit (`-ferror-limit=`, 19 by default); the work goes on, as in Clang.
  `incsearch`
  finds included files for `c99core`: `IncludeSearch` (the lists of directories and the search
  rules), `FileAccess` (the two functions through which it reaches files), `HostFileAccess` (the
  host's file system) and `IncludeDefaults` (the default directories of a target: Linux's, subc's
  own headers then the C library's; macOS's, `<sysroot>/usr/local/include`, subc's own,
  `<sysroot>/usr/include`). `incsearch` uses `c99core`; `c99core` must never use `incsearch` or
  touch the file system for `#include`: it asks its embedder through `PPIncludeHandler`. The driver
  is `subc.c` (`-c` and `-fsyntax-only` parse the translation unit; `-Xsubc-token-stream` runs
  the token stream alone),
  `DriverOptions.c` (the command line, with `-resource-dir`), `ResourceDir.c` (finds the resource
  directory, `../lib/subc` next to the executable, when `-resource-dir` is not given),
  `DeploymentTarget.c` (decides the deployment target of a macOS target from the target name,
  `-mmacosx-version-min=`, the environment and the SDK's default, which `subc.c` gives it once it
  has read the SDK's settings), `MacosSdk.c` (runs `/usr/bin/xcrun --show-sdk-path` on a Mac and
  parses the text of the SDK's `SDKSettings.json` for its default deployment target; `subc.c` reads
  the file, and takes the SDK of a macOS target from `-isysroot`, `--sysroot`, `SDKROOT`, then
  `xcrun`) and `PrintPreprocessed.c` (the `-E` printer and `-dM`; with `--debug`, the printing of
  every token to stderr: the preprocessor's with `-E`, the token stream's, as the parser consumes
  them, with `-c` and `-fsyntax-only`). The `*.templ.c` templates are compiled separately
  (`template_check`) and linked only into the unit tests.
- `lib/include/` - subc's own standard headers, the ones the C library expects from the compiler:
  plain C11 for any compiler, no `#if` on the architecture (one `#ifdef __APPLE__`), only the
  target's predefined macros and the `__builtin_va_*` and `__builtin_offsetof` names; but for
  `stdatomic.h`, whose `__c11_atomic_*` builtins only subc and Clang have. `sys/cdefs.h` is not
  standard: it includes the C library's (`#include_next`) and takes back glibc's definition of
  `__attribute__` as nothing for a compiler that is neither GCC nor Clang. The build
  copies them to `lib/subc/include/` next to the executable's directory (`cmake/SyncFiles.cmake`,
  which removes everything else there; `cmake/SyncDestination.cmake` checks the directory first and
  is tested alone: never run the script with a path that leads to `/`;
  `tests/headers/test_header_copies.py` tests both and an installation, the ctest test
  `own_headers_copied`). `tests/headers/probe.c` checks them against the building compiler (the
  ctest test `own_headers_compile`; on macOS `own_headers_compile_arm64` and
  `own_headers_compile_x86_64`), with `stdatomic.h` if that is Clang.
  `tests/headers/check_probe_atomic.py` compiles what `subc -E` makes of
  `tests/headers/probe_atomic.c`, all of `stdatomic.h` in use, with the host's Clang, if it has one
  (`own_stdatomic_compiled`; on macOS with `_arm64` and `_x86_64` too).
  `tests/headers/probe_cdefs.c` checks the attributes in and after the headers of the host's C
  library, with subc (`own_cdefs_parse`) and with the building compiler, told on Linux not to define
  `__GNUC__` (`own_cdefs_compile`; on macOS with `_arm64` and `_x86_64`).
- `tests/unit/` - unit tests, compiled into the single executable `all_tests`, and test-only
  helpers such as `TestSourceMgr` (a SourceMgr that captures diagnostics), `MemFileAccess` (a
  file system in memory), `LayoutFixture` (builds the layout fixtures of
  `tests/layout/expected.txt` with a `TypeTable` and compares them with their expectations),
  `ConstCases` (reads the cases of `tests/consteval/expected.txt`), `BodyReader` (reads each
  function body of a parse while it is there) and `FloatFixture` (a
  `TypeTable` over one target, floating values written as their encodings, and a hostile
  floating-point environment). `test_parse_body_errors.c` breaks a token at a time of 60 functions.
  A test with a limit of processor time takes it from `TEST_MAX_SECONDS()` (`test_common.h`), which
  allows more under the address sanitizer.
- `tests/filecheck/` - `*.check.c` tests that run `subc` and match its output. Their input
  files (headers, trees of directories) live under `tests/filecheck/Inputs/` and must not be
  named `*.check.c`. The runner sets `SDKROOT` to `Inputs/macos-bare-sdk` for every test and
  removes `MACOSX_DEPLOYMENT_TARGET`; `REQUIRES: macos` runs a test only on a Mac.
- `tests/own_sources.py` - parses each `.c` file of `src/` but the templates with subc, function
  bodies too, on the host's headers: to its end, and no diagnostic but Clang's warning on
  `INFINITY` in `ConstFloatHost.c` (the ctest test `own_sources_parse`). On x86-64 macOS, whose SDK
  has `asm` in inline functions, `--unsupported-outside` makes an error `... not supported yet`
  outside of the project known: it is counted and named. `tests/test_own_sources.py` tests the
  script with a fake subc (the ctest test `own_sources_script`).
- `tests/sweep/` - `test_sweep.py`, the tests of `utils/sweep-system-headers.py`, and those of
  its `--parse` mode: `test_sweep_parse.py`, how it runs and what it reports, and
  `test_sweep_inventory.py`, what it wants from subc's output (`parse_case.py` is what the two
  share). `fake_pp.py`, a small preprocessor, plays the reference compiler and subc, and for
  `--parse` compiles as a JSON file says.
- `tests/trees/` - `test_compare_trees.py`, the tests of `utils/compare-trees.py`: whole runs with
  `fake_tree_tools.py`, which plays subc and Clang from `captured/` (C files with what the real ones
  wrote for them), the differences nearest to each rule (`tree_nearest.py`), and, with
  `tree_mutations.py`, a change of each field, key and node of the captured trees in turn, each of
  which must be found (the ctest test `compare_trees_script`).
  `inputs/` are C files without headers that have each kind of node; `inputs.txt` lists them, with
  the targets and versions of those that are not for all, and names in comments the `gnu-*.c`, which
  subc does not support yet; `expected.txt` is what a run over them compares and `own.txt` what one
  over `src/` compares at least, with the rules it uses, both written by the script (the ctest tests
  `trees_inputs` and `trees_own_sources`; the latter not on x86-64 macOS, whose headers have `asm`).
  `test_tree_kinds.py` has a row for each enumerator of `ExprKind`, `ExprOp`, `CastKind`, `StmtKind`
  and `InitKind`, by which node it shows in the inputs: a new one needs a row and an input, and a
  `gnu-*.c` that subc takes is to be listed (the ctest test `trees_kinds`).
- `tests/layout/` - `fixtures.txt`, records, typedefs, enumerations and objects in a line-based
  format (described in `utils/measure-layout.py`; `atomic:TYPE` is an atomic type, `const:TYPE` and
  `volatile:TYPE` qualified ones, `typedef NAME[DIM]...` and `object NAME[DIM]...` arrays), and
  `expected.txt`, the same fixtures with the layouts GCC and Clang give them on the four targets
  (GCC's on Linux where the two differ, Clang's on macOS).
  A fixture with the line `arrays clang` has Clang's layout on Linux too: GCC aligns an array of
  atomics as if its elements were not atomic. `expected.txt` is the output of
  `utils/measure-layout.py`: never edit it by hand; edit `fixtures.txt` and regenerate it.
  `check_parser_layouts.py` turns every fixture into C with `_Static_assert`s on its layout and
  checks it with `subc -fsyntax-only` on the four targets (the ctest test
  `layout_fixtures_parsed`). `check_layout_assertions.py` appends subc's layout assertions and
  bit-field objects (`-Xsubc-layout-asserts`, `-Xsubc-bit-field-objects`) of every fixture and of
  the inputs of the `layout-asserts*` FileCheck tests to their text preprocessed by `subc -E` and
  compiles them with each reference compiler the host has, chosen by its predefined macros (GCC and
  Clang on Linux, Clang on a Mac); a failed assertion must be a difference between GCC and Clang
  that `expected.txt` (or the input's `LAYOUT-DIFFERS:` lines) records, on the side that is not the
  target's reference, or for the arrays of atomics on GCC's (`arrays clang`, or the input's
  `LAYOUT-FOLLOWS-CLANG:` lines) (the ctest test `layout_assertions_compiled`).
  `test_check_layout_assertions.py` tests it with `fake_layout_tools.py`, which plays subc and the
  compilers (the ctest test `layout_assertions_script`).
- `tests/consteval/` - `cases.txt`, constant operations (an operator, its operand type and its
  operands) in a line-based format (described in `utils/measure-consteval.py`), hand-written
  from the facts first, then generated; and `expected.txt`, the same cases with the value, the
  problem and the undefined behaviour Clang 18 gives them on the four targets. `expected.txt` is
  the output of `utils/measure-consteval.py`: never edit it by hand.
- `tests/runner/` - `test_filecheck_runner.py`, the tests of `utils/run-filecheck-tests.py`: what
  happens to the processes of a test that ends, is out of time or is interrupted, and what an
  abnormal end of subc gives (the ctest test `filecheck_runner_script`).
- `tests/measure/` - `test_measure.py`, the tests of `utils/measure-layout.py`, with
  `fake_cc.py`, a fake compiler that plays Clang and GCC; `test_measure_consteval.py`, the tests
  of `utils/measure-consteval.py`, with `fake_consteval_cc.py`, which plays Clang.
- `utils/` - `reference_compilers.py` (what the scripts that run GCC and Clang on subc's output
  share: the processes with their limits, their output read whole or as it comes, what a compiler is
  by its macros, the parts of subc's output, the compilation of the assertions and of the bit-field
  objects after a text),
  `templ.py` (template processor), `gen-builtins.py` (writes `src/builtins.def` from
  Clang 18's `Builtins.def`), `file-check.py` (FileCheck clone, see `--man`),
  `run-filecheck-tests.py` (each RUN line in a process group of its own, killed whole when it ends
  or its time is out, `--timeout`; a crash or a sanitizer's report of subc fails the test, whatever
  the RUN line says), `subc_status.py` (what the scripts that run subc share: the statuses that are
  its own, the one a sanitizer's report gets, and which lines of its output are its diagnostics),
  `format.sh`, `sweep-system-headers.py` (compares
  subc's preprocessor with a reference compiler on the machine's system headers; the headers that
  must match are in `sweep-promised.txt`, the known differences with their reasons in
  `sweep-expected.txt`, and for macOS in `sweep-promised-macos.txt` and
  `sweep-expected-macos.txt`), `sweep_parse.py` (its `--parse` mode: how a header is checked, the
  results, the recorded rejections, refusals, totals and differences), `sweep_inventory.py` (what
  subc must have asserted of a header, from Clang's JSON AST), `compare-trees.py` (compares subc's
  trees with Clang's), `tree_clang.py` (reads Clang's JSON a declaration at a time and makes subc's
  nodes of it: the tables of what is compared), `tree_subc.py` (reads `-Xsubc-dump-trees`),
  `tree_compare.py` (the walk over both), `tree_rules.py` (the rules for what is meant to differ; it
  reads `src/attrs.def` for the attributes that subc drops), `measure-layout.py` (measures the
  layout fixtures with GCC and Clang and writes `tests/layout/expected.txt`),
  `measure-consteval.py` (measures the constant cases with Clang 18 and writes
  `tests/consteval/expected.txt`; its header lists the problem names shared with the constant
  evaluator).
- `doc/` - `CodingStyle.md`, `templ.md`, `c99-spec.md` (the C99 standard; huge, search it
  instead of reading it; subc targets C11, so check where C11 differs). SourceMgr is documented
  in `src/SourceMgr.h`.
- `external/` - third-party code; do not modify.
- `dz/` - issue tracker (ditz2). Use `dz list`, `dz show <id>`, `dz help agents`; one component
  per library.

## Generated files

These are generated from templates by `utils/templ.py` (see `doc/templ.md`). Never edit them by
hand: edit the template and run the `gen-templates` target. The substitutions are in the root
`CMakeLists.txt`.

| Template | Generated |
|---|---|
| `vector.templ.{h,c}` | `VoidVector.{h,c}` |
| `small_vector.templ.{h,c}` | `SmallVoidVector.{h,c}`, `StringRefVector.{h,c}` |
| `HashTable.templ.{h,c}` | `UintptrVoidTable.{h,c}`, `StringRefVoidTable.{h,c}` |

## Adding a module

1. `src/Module.h` (with doc-comments) and `src/Module.c`; add the `.c` to `src/CMakeLists.txt`.
2. `tests/unit/test_module.c` exposing `int test_module_main(void)`, using the macros in
   `tests/unit/test_common.h`.
3. Register the test in three places: the source list and an `add_test` line in
   `tests/unit/CMakeLists.txt`, and the table in `tests/unit/consolidated_tests.c`.

## FileCheck tests

```c
// RUN: { ! %subc %s 2>&1; } | %filecheck %s

"\xZZ"; // CHECK: {{.*}}.c:[[@LINE]]:2: error: \x used with no following hex digits
```

`%subc` is a small shell script, in the test's own temporary directory, that runs the compiler with
the same arguments, input, output and status, and records an end that subc does not have: by a
signal, with another status than 0 and 1, or with that of a sanitizer's report (the runner gives
those one of their own, 86, through `ASAN_OPTIONS`, `LSAN_OPTIONS` and `UBSAN_OPTIONS`). A test
fails if one of its RUN lines ends with another status than 0 or in time-out, and also, whatever its
RUN lines say, after such an end of subc. An `XFAIL` covers neither that, nor a RUN line that is out
of time or cannot be executed, nor a test without RUN lines. So a RUN line must read all that subc
writes (`| grep error | sed -n 1p`, not `| grep -m 1 error`): SIGPIPE is such an end
too. When a RUN line ends, all that it left running is killed.

`%bin` is the directory of the compiler itself (for a test of how it is started), `%filecheck` is
`utils/file-check.py` (run by the runner's Python), `%s` is the test file, `%S` its directory as an
absolute path, `%t` a file name in the test's temporary directory. Supported directives: `RUN`,
`REQUIRES`, `XFAIL`, `CHECK`, `CHECK-NEXT`, `CHECK-NOT`. Matching is literal except for
`{{regex}}` and `[[@LINE]]` / `[[@LINE+n]]` / `[[@LINE-n]]`.
