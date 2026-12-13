# Conditional Inclusion Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The preprocessor implements `#if`, `#ifdef`, `#ifndef`, `#elif`, `#else` and `#endif`, with `defined` and the evaluation of `#if` expressions.

**Architecture:** An expression evaluator (`src/PPExpr.c`) reads the rest of a directive through the normal macro expansion, with the end of the line as the end of the input, and computes in 64-bit `intmax_t`/`uintmax_t`. The conditional directives (`src/PPCond.c`) keep a stack of open conditionals and skip the lines of groups that are not taken, lexing them with malformed literals silenced.

**Tech Stack:** C11, CMake + Ninja, the unit-test harness in `tests/unit` and the FileCheck tests.

**Spec:** `doc/superpowers/specs/2026-12-13-pp-conditionals-design.md`. The spec wins over this plan; report any disagreement.

## Global Constraints

- **Never `cd`.** Stay in the project root; use relative paths.
- Follow `doc/CodingStyle.md` and `CLAUDE.md`: plain C, doc-comments on every function and field, private fields end in `_`, allocate with the `xmalloc` family, no state outside `SourceMgr` and `PP`.
- The build uses `-Wall -Wextra -Werror`: zero warnings, with gcc and clang.
- Run `./utils/format.sh` before each commit.
- Comments describe the code. They do not refer to a plan, a task, a review or a section of a design document.
- Prove that each new test can fail: break the code it tests, see it fail, restore the code. Say in the task report what you broke.
- Commit messages: `Area: Summary`, ending with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.
- The compiler itself must never execute a signed overflow, a division by zero or an out-of-range shift while evaluating an expression: all arithmetic on unsigned 64-bit values (`hostmax_t` and its helpers in `src/HostTypes.h` where they fit).
- Message texts are exact; they are listed in the spec and appear in the tables below.
- Every existing test passes without being edited, except tests that pin `invalid preprocessing directive` for one of the six directives.

Commands:

```bash
cmake --build cmake-build-debug
./cmake-build-debug/tests/unit/all_tests <pattern>
python3 utils/run-filecheck-tests.py --build-dir cmake-build-debug --source-dir . tests/filecheck
/tmp/dz-audit/verify.sh                                      # gcc+clang, Debug+Release, ctest, FileCheck (about 15 min)
cmake --build /tmp/dz-audit/build-san && /tmp/dz-audit/build-san/tests/unit/all_tests <pattern>   # ASan+UBSan
```

## About the expected values

The tables of this plan were produced by running Clang 18 on every case, then adjusted where the spec differs from Clang on purpose (each adjustment is named next to its table). They are therefore right wherever this design follows Clang, and they have not been run against subc. If a real result differs from a table, do not change the expectation to match: work out from the spec which is right, and report it. A row whose diagnostics say "the existing diagnostic of the number or literal parser" has no fixed text here: take it from the real output, check that it is the diagnostic of `ParseHostInt_parse()`, `ParseString_parseLiteral()` or the lexer for that token, and pin it.

Format of a diagnostic: `KIND L:C message`, as `checkDiags()` of `tests/unit/PPFixture.h` describes it (`KIND L:C+N message` when it has a range; the tables leave ranges out, because Clang's are not this compiler's: write the test so that it compares kind, line, column and message, and check the ranges of a few diagnostics by hand against the spec's rule that an error is located at the offending token).

## Review Focus

1. Unevaluated operands: a division by zero or an overflow on the side that is not evaluated must report nothing and must not make the expression invalid; a syntax error there still must. Rows E72 to E87.
2. The compiler's own arithmetic: no signed overflow, division by zero or oversized shift in `src/PPExpr.c` for any input. The sanitizer build runs every row of table E.
3. A skipped group must not report malformed literals, and must not treat a `#endif` inside a comment as a directive. Rows S28 and S29.
4. The lexer's quiet-literals switch must be off again after a skipped group, also when the group ends at the end of the buffer. Task 2, `test_skip_restores_lexer`.
5. Open conditionals at the end of a buffer are reported once, innermost first, and not again on later calls of `PP_next()`. Rows S17 to S19 and `test_unterminated_once`.

---

### Task 1: The expression evaluator

**Files:**
- Create: `src/PPExpr.c` (add to `src/CMakeLists.txt`), `tests/unit/test_pp_expr.c` (register as `pp_expr`)
- Modify: `src/PPInternal.h`, `src/PP.h`, `src/PP.c`, `src/PPExpand.c`, `src/SourceMgr.h` (new warning IDs), `src/ParseHostInt.h`, `src/ParseHostInt.c`, `tests/unit/test_parsehostint.c`

**Interfaces:**
- Produces, in `src/PPInternal.h`:

```c
/// Evaluate the rest of the current directive as the expression of #if or #elif (C11
/// 6.10.1p4): macro-expand its tokens, evaluate `defined`, and compute the value.
///
/// \param pp The preprocessor. The current token of its lexer is the last token of the
///   directive before the expression (the directive name). The expansion stack is empty.
/// \param value Receives whether the value is not zero; false if the expression is invalid.
/// \return true if the expression is valid; otherwise an error has been reported. In both
///   cases the current token of the lexer is the TOK_EOL or TOK_EOF that ends the directive,
///   and the expansion stack is empty.
bool PP_evalCondition(PP *pp, bool *value);
```

- New warning IDs in `src/SourceMgr.h`: `WARN_PP_OVERFLOW`, `WARN_PP_SIGN_CONVERSION`, `WARN_IMPLICITLY_UNSIGNED_LITERAL`, `WARN_MULTICHAR`, `WARN_EXPANSION_TO_DEFINED`.
- The token source gets a mode for reading the rest of a directive through macro expansion (spec: "Where the code goes"): while it is on, `PP_readSource()` returns its end-of-input token when the lexer reaches the `TOK_EOL` or `TOK_EOF` of the line, without consuming it, and does none of its start-of-line work. `readToken()` of `src/PPExpand.c` is made available to `src/PPExpr.c` for reading the operand of `defined` without expansion.

Decisions:
- A recursive-descent or precedence-climbing parser over tokens read with `PP_expandNext()`, white space skipped. One token of look-ahead. A chain of binary operators of the same or lower precedence is a loop, not recursion.
- A value is a 64-bit pattern plus an "is unsigned" flag. An "evaluated" flag is passed down; diagnostics about values are reported only when it is set.
- Every recursive entry of the parser (a parenthesis, a unary operator, an arm of `? :`) counts towards one depth limit of 256, with the error `expression nested too deeply` at the token that exceeds it. Binary operators do not recurse: a chain of them is parsed in one function with an explicit stack of pending operators, one per precedence level. (As first built, the right operand of a binary operator of higher precedence was a counted recursive call; the reviews changed that: counting it made the limit on parentheses depend on the operators around them, and not counting it left the recursion uncounted.)
- Validity: besides the parser's own errors, the expression is invalid if a token read for it has `TOKEN_FLAG_ERROR` (the lexer reported it), or if macro expansion reported an error while the directive's tokens were read. For the second, `PP` gets a counter of the errors reported by `src/PPExpand.c` (the unterminated invocation, the wrong number of arguments, arguments nested too deeply, the invalid paste; not warnings), a `size_t` incremented where each is reported; the evaluator compares it before and after. (Added by the reviews: the counter also counts an expansion that is too large, and a second counter, `PP::directiveBadTokens_`, counts the malformed tokens that macro expansion reads for the directive, so that one that the expansion drops also makes the expression invalid.) The `SourceMgr`'s error counts are not used for this: they saturate and include promoted warnings.
- A constant that `ParseHostInt_parseAllowTooLarge()` flags as too large is unsigned; its value is not looked at.
- `src/ParseHostInt.h` gets `bool ParseHostInt_parseAllowTooLarge(SourceMgr *sm, SMRange r, ParsedInt *pi, bool *tooLarge);`: like `ParseHostInt_parse()`, except that a value above 2^64-1 is not an error: `*tooLarge` is set, nothing is reported for it, and the value of the result is unspecified. The evaluator uses it in unevaluated operands; `ParseHostInt_parse()` is implemented on top of it. Its tests go in `tests/unit/test_parsehostint.c`.
- Entry and exit state: the evaluator does not change `PP::atLineStart_`. On return the lexer's current token is the `TOK_EOL` or `TOK_EOF` of the directive and nothing is pending (`PP::lexPending_` is false), which is what the directive dispatcher's caller expects.
- After the expression (valid or not), the expansion stack is emptied with `PP_popAllContexts()` and the rest of the line is skipped.

- [ ] **Step 1: Write the failing tests** in `tests/unit/test_pp_expr.c`.

The helper `checkExpr(before, expr, branch, diagnostics)` builds the source `before` followed by the line `XXX ` + `expr` (the three letters and the space take the columns of `#if `) and by the two lines `#define ZZZ 1` and two spaces, `ZZZ after`. It preprocesses up to the identifier `XXX` with `PP_next()`, sets `PP::atLineStart_` to true as it is when the dispatcher runs a directive (the test includes `PPInternal.h`), calls `PP_evalCondition()`, and checks:
- `branch` is `T`: the function returned true and the value is true. `F`: the value is false;
- the function returned false exactly when one of the expected diagnostics is an error;
- the captured diagnostics, described as `checkDiags()` does but without ranges, equal `diagnostics`;
- afterwards the lexer's current token ends the line, nothing is pending, the expansion stack is empty, and the rest of the output is exactly white space, `1`, white space, `after`, a new-line: the `#define` after the expression was executed as a directive and the indented line was read normally.

Table E, one row per call with nothing before the line. Adjusted from Clang: rows whose expression ends in a stray `)`, `:` or `,` are `F` (Clang reports the error and still takes the value); rows marked "the existing diagnostic" as explained above. Rows E171 to E202 compare a result with its exact value, so that a wrong wrapped value fails even when the warning is right; rows E203 to E228 exercise precedence and associativity, and rows E203, E205, E206, E208 to E217, E219, E222 to E224, E226 to E228 and E250 to E254 have a value that differs under a wrong grouping. Row E255 needs the unsignedness of a too-large constant in an arm that is not evaluated; row E256 is malformed after the point where its value overflows and must still be an error.

| # | Expression | Branch | Diagnostics |
|---|---|---|---|
| E1 | `2 + 3 * 4 == 14` | T | none |
| E2 | `10 - 4 - 3 == 3` | T | none |
| E3 | `1 ? 2 : 0 ? 3 : 4` | T | none |
| E4 | `(1 ? 0 : 1) ? 3 : 0` | F | none |
| E5 | `-2 * -3 == 6` | T | none |
| E6 | `!0 == 1` | T | none |
| E7 | `~0 == -1` | T | none |
| E8 | `1 << 2 + 1 == 8` | T | none |
| E9 | `(7 & 3) == 3` | T | none |
| E10 | `7 & 3 == 3` | T | none |
| E11 | `(6 ^ 3) == 5` | T | none |
| E12 | `(6 \| 3) == 7` | T | none |
| E13 | `1 < 2 && 2 > 1 && 1 <= 1 && 2 >= 2 && 1 != 2` | T | none |
| E14 | `0 \|\| 0` | F | none |
| E15 | `1 && 0` | F | none |
| E16 | `0 \|\| 2` | T | none |
| E17 | `+5 == 5` | T | none |
| E18 | `- -5 == 5` | T | none |
| E19 | `!!7 == 1` | T | none |
| E20 | `17 % 5 == 2` | T | none |
| E21 | `17 / 5 == 3` | T | none |
| E22 | `-17 / 5 == -3` | T | none |
| E23 | `-17 % 5 == -2` | T | none |
| E24 | `17 % -5 == 2` | T | none |
| E25 | `1 ? 2 : 3 ? 4 : 5` | T | none |
| E26 | `0 ? 1 : 0 ? 2 : 3` | T | none |
| E27 | `(1, 2)` | T | none |
| E28 | `1, 2` | F | error 1:6 expected end of line in preprocessor expression |
| E29 | `1 ? 2, 3 : 4` | T | none |
| E30 | `9223372036854775807 + 1` | T | warning 1:25 integer overflow in preprocessor expression |
| E31 | `-9223372036854775807 - 1` | T | none |
| E32 | `-9223372036854775807 - 2` | T | warning 1:26 integer overflow in preprocessor expression |
| E33 | `9223372036854775807 * 2` | T | warning 1:25 integer overflow in preprocessor expression |
| E34 | `4611686018427387904 * 2` | T | warning 1:25 integer overflow in preprocessor expression |
| E35 | `- (-9223372036854775807 - 1)` | T | warning 1:5 integer overflow in preprocessor expression |
| E36 | `(-9223372036854775807 - 1) / -1` | T | warning 1:32 integer overflow in preprocessor expression |
| E37 | `(-9223372036854775807 - 1) % -1` | F | none |
| E38 | `(-9223372036854775807 - 1) % -1 == 0` | T | none |
| E39 | `18446744073709551615u + 1 == 0` | T | none |
| E40 | `0u - 1 == 18446744073709551615u` | T | none |
| E41 | `1 << 63` | T | warning 1:7 integer overflow in preprocessor expression |
| E42 | `1 << 62` | T | none |
| E43 | `3 << 62` | T | warning 1:7 integer overflow in preprocessor expression |
| E44 | `1u << 63` | T | none |
| E45 | `1 << 64` | F | warning 1:7 integer overflow in preprocessor expression |
| E46 | `1u << 64` | F | warning 1:8 integer overflow in preprocessor expression |
| E47 | `1 << -1` | F | warning 1:7 integer overflow in preprocessor expression |
| E48 | `-1 << 1` | T | none |
| E49 | `-1 >> 1 == -1` | T | none |
| E50 | `-8 >> 1 == -4` | T | none |
| E51 | `1 >> 64` | F | warning 1:7 integer overflow in preprocessor expression |
| E52 | `0x8000000000000000 >> 63 == 1` | T | none |
| E53 | `1 >> -1` | F | warning 1:7 integer overflow in preprocessor expression |
| E54 | `8u >> 65` | F | warning 1:8 integer overflow in preprocessor expression |
| E55 | `-1 < 0u` | F | warning 1:8 left side of operator converted from negative value to unsigned: -1 to 18446744073709551615 |
| E56 | `0u > -1` | F | warning 1:8 right side of operator converted from negative value to unsigned: -1 to 18446744073709551615 |
| E57 | `-1 == 18446744073709551615u` | T | warning 1:8 left side of operator converted from negative value to unsigned: -1 to 18446744073709551615 |
| E58 | `2 - 3u > 0` | T | none |
| E59 | `-1 + 0u` | T | warning 1:8 left side of operator converted from negative value to unsigned: -1 to 18446744073709551615 |
| E60 | `1 ? -1 : 0u` | T | none |
| E61 | `(1 ? -1 : 0u) > 0` | T | none |
| E62 | `-1 > 0` | F | none |
| E63 | `-1 * 1u` | T | warning 1:8 left side of operator converted from negative value to unsigned: -1 to 18446744073709551615 |
| E64 | `-6 / 2u` | T | warning 1:8 left side of operator converted from negative value to unsigned: -6 to 18446744073709551610 |
| E65 | `0u - 1 > 0` | T | none |
| E66 | `-1 & 0u` | F | warning 1:8 left side of operator converted from negative value to unsigned: -1 to 18446744073709551615 |
| E67 | `-1 << 0u` | T | none |
| E68 | `1 << 1u == 2` | T | none |
| E69 | `-1 < 0 && 0u < 1` | T | none |
| E70 | `1 / 0` | F | error 1:7 division by zero in preprocessor expression |
| E71 | `1 % 0` | F | error 1:7 remainder by zero in preprocessor expression |
| E72 | `0 && 1 / 0` | F | none |
| E73 | `1 \|\| 1 / 0` | T | none |
| E74 | `0 ? 1 / 0 : 2` | T | none |
| E75 | `1 ? 2 : 1 / 0` | T | none |
| E76 | `0 \|\| 1 / 0` | F | error 1:12 division by zero in preprocessor expression |
| E77 | `1 && 1 % 0` | F | error 1:12 remainder by zero in preprocessor expression |
| E78 | `0 && (9223372036854775807 + 1)` | F | none |
| E79 | `1 \|\| -1 < 0u` | T | none |
| E80 | `0 && 1 << 64` | F | none |
| E81 | `0 && (1 / 0 \|\| 1)` | F | none |
| E82 | `1 ? 1 : (0 ? 1/0 : 1/0)` | T | none |
| E83 | `0 ? 1 : 1 / 0` | F | error 1:15 division by zero in preprocessor expression |
| E84 | `0 && 1 +` | F | error 1:13 expected value in expression |
| E85 | `0 && (` | F | error 1:11 expected value in expression |
| E86 | `0 && 1.5` | F | error 1:10 floating point literal in preprocessor expression |
| E87 | `1 \|\| undefined_fn(1)` | F | error 1:10 function-like macro 'undefined_fn' is not defined |
| E88 | `0x10 == 16` | T | none |
| E89 | `010 == 8` | T | none |
| E90 | `0 == 0` | T | none |
| E91 | `10u == 10` | T | none |
| E92 | `10U == 10` | T | none |
| E93 | `10l == 10` | T | none |
| E94 | `10LL == 10` | T | none |
| E95 | `10ull == 10` | T | none |
| E96 | `10lu == 10` | T | none |
| E97 | `0x7fffffffffffffff > 0` | T | none |
| E98 | `9223372036854775807 > 0` | T | none |
| E99 | `9223372036854775808 > 0` | T | warning 1:5 integer literal is too large to be represented in a signed integer type, interpreting as unsigned |
| E100 | `0x8000000000000000 > 0` | T | none |
| E101 | `01000000000000000000000 > 0` | T | none |
| E102 | `18446744073709551615 > 0` | T | warning 1:5 integer literal is too large to be represented in a signed integer type, interpreting as unsigned |
| E103 | `18446744073709551616` | F | (the existing diagnostic of the number or literal parser; see below) |
| E104 | `0xFFFFFFFFFFFFFFFF == -1` | T | warning 1:24 right side of operator converted from negative value to unsigned: -1 to 18446744073709551615 |
| E105 | `1.5` | F | error 1:5 floating point literal in preprocessor expression |
| E106 | `1e5` | F | error 1:5 floating point literal in preprocessor expression |
| E107 | `0x1p3` | F | error 1:5 floating point literal in preprocessor expression |
| E108 | `1.` | F | error 1:5 floating point literal in preprocessor expression |
| E109 | `.5` | F | error 1:5 floating point literal in preprocessor expression |
| E110 | `08` | F | (the existing diagnostic of the number or literal parser; see below) |
| E111 | `0x` | F | (the existing diagnostic of the number or literal parser; see below) |
| E112 | `1i` | F | (the existing diagnostic of the number or literal parser; see below) |
| E113 | `12abc` | F | (the existing diagnostic of the number or literal parser; see below) |
| E114 | `10lul` | F | (the existing diagnostic of the number or literal parser; see below) |
| E115 | `'a' == 97` | T | none |
| E116 | `'\0' == 0` | T | none |
| E117 | `'\n' == 10` | T | none |
| E118 | `'\377' < 0` | T | none |
| E119 | `'\377' == -1` | T | none |
| E120 | `'\x41' == 65` | T | none |
| E121 | `'ab' == 24930` | T | warning 1:5 multi-character character constant |
| E122 | `'abcd' == 1633837924` | T | none |
| E123 | `'abcde' == 1650680933` | T | warning 1:5 multi-character character constant / warning 1:5 character constant too long for its type |
| E124 | `'\q'` | F | (the existing diagnostic of the number or literal parser; see below) |
| E125 | `''` | F | (the existing diagnostic of the number or literal parser; see below) |
| E126 | `L'a' == 97` | F | (the existing diagnostic of the number or literal parser; see below) |
| E127 | `'a' + 1 == 'b'` | T | none |
| E128 | `undefined` | F | none |
| E129 | `undefined == 0` | T | none |
| E130 | `true` | F | none |
| E131 | `false` | F | none |
| E132 | `int` | F | none |
| E133 | `undefined(1)` | F | error 1:5 function-like macro 'undefined' is not defined |
| E134 | `undefined (1)` | F | error 1:5 function-like macro 'undefined' is not defined |
| E135 | `undefined + (1)` | T | none |
| E136 | `if` | F | none |
| E137 | (empty) | F | error 1:5 expected value in expression |
| E138 | `1 +` | F | error 1:8 expected value in expression |
| E139 | `1 2` | F | error 1:7 token is not a valid binary operator in a preprocessor subexpression |
| E140 | `"str"` | F | error 1:5 invalid token at start of a preprocessor expression |
| E141 | `(1` | F | error 1:7 expected ')' in preprocessor expression / note 1:5 to match this '(' |
| E142 | `1)` | F | error 1:6 expected end of line in preprocessor expression |
| E143 | `()` | F | error 1:6 expected value in expression |
| E144 | `1 ? 2` | F | error 1:10 expected ':' / note 1:7 to match this '?' |
| E145 | `1 ? 2 :` | F | error 1:12 expected value in expression |
| E146 | `1 = 1` | F | error 1:7 token is not a valid binary operator in a preprocessor subexpression |
| E147 | `* 2` | F | error 1:5 invalid token at start of a preprocessor expression |
| E148 | `1 + * 2` | F | error 1:9 invalid token at start of a preprocessor expression |
| E149 | `1 +)` | F | error 1:8 expected value in expression |
| E150 | `(1 + 2` | F | error 1:11 expected ')' in preprocessor expression / note 1:5 to match this '(' |
| E151 | `((1)` | F | error 1:9 expected ')' in preprocessor expression / note 1:5 to match this '(' |
| E152 | `1 ? : 2` | F | error 1:9 invalid token at start of a preprocessor expression |
| E153 | `? 1 : 2` | F | error 1:5 invalid token at start of a preprocessor expression |
| E154 | `1 :` | F | error 1:7 expected end of line in preprocessor expression |
| E155 | `1 2 3` | F | error 1:7 token is not a valid binary operator in a preprocessor subexpression |
| E156 | `1 @` | F | error 1:7 token is not a valid binary operator in a preprocessor subexpression |
| E157 | `@` | F | error 1:5 invalid token at start of a preprocessor expression |
| E158 | `1 ++ 2` | F | error 1:7 token is not a valid binary operator in a preprocessor subexpression |
| E159 | `1 -- 2` | F | error 1:7 token is not a valid binary operator in a preprocessor subexpression |
| E160 | `!` | F | error 1:6 expected value in expression |
| E161 | `~` | F | error 1:6 expected value in expression |
| E162 | `1 &&` | F | error 1:9 expected value in expression |
| E163 | `&& 1` | F | error 1:5 invalid token at start of a preprocessor expression |
| E164 | `1 ? 2 : 3 : 4` | F | error 1:15 expected end of line in preprocessor expression |
| E165 | `1 ; 2` | F | error 1:7 token is not a valid binary operator in a preprocessor subexpression |
| E166 | `{` | F | error 1:5 invalid token at start of a preprocessor expression |
| E167 | `1 == == 2` | F | error 1:10 invalid token at start of a preprocessor expression |
| E168 | `1 < < 2` | F | error 1:9 invalid token at start of a preprocessor expression |
| E169 | `1 <<` | F | error 1:9 expected value in expression |
| E170 | `(1))` | F | error 1:8 expected end of line in preprocessor expression |
| E171 | `(9223372036854775807 + 1) == (-9223372036854775807 - 1)` | T | warning 1:26 integer overflow in preprocessor expression |
| E172 | `(-9223372036854775807 - 2) == 9223372036854775807` | T | warning 1:27 integer overflow in preprocessor expression |
| E173 | `(9223372036854775807 * 2) == -2` | T | warning 1:26 integer overflow in preprocessor expression |
| E174 | `(4611686018427387904 * 2) == (-9223372036854775807 - 1)` | T | warning 1:26 integer overflow in preprocessor expression |
| E175 | `(- (-9223372036854775807 - 1)) == (-9223372036854775807 - 1)` | T | warning 1:6 integer overflow in preprocessor expression |
| E176 | `((-9223372036854775807 - 1) / -1) == (-9223372036854775807 - 1)` | T | warning 1:33 integer overflow in preprocessor expression |
| E177 | `(1 << 63) == (-9223372036854775807 - 1)` | T | warning 1:8 integer overflow in preprocessor expression |
| E178 | `(3 << 62) == -4611686018427387904` | T | warning 1:8 integer overflow in preprocessor expression |
| E179 | `(1 << 64) == 0` | T | warning 1:8 integer overflow in preprocessor expression |
| E180 | `(1u << 64) == 0` | T | warning 1:9 integer overflow in preprocessor expression |
| E181 | `(1 << -1) == 0` | T | warning 1:8 integer overflow in preprocessor expression |
| E182 | `(1 >> 64) == 0` | T | warning 1:8 integer overflow in preprocessor expression |
| E183 | `(-1 >> 64) == -1` | T | warning 1:9 integer overflow in preprocessor expression |
| E184 | `(8u >> 65) == 0` | T | warning 1:9 integer overflow in preprocessor expression |
| E185 | `(-8 >> 1) == -4` | T | none |
| E186 | `(1 >> -1) == 0` | T | warning 1:8 integer overflow in preprocessor expression |
| E187 | `(0xffffffffffffffffu << 1) == 0xfffffffffffffffeu` | T | warning 1:26 integer overflow in preprocessor expression |
| E188 | `(1u << 63 << 1) == 0` | T | warning 1:15 integer overflow in preprocessor expression |
| E189 | `(1u << 63) == 0x8000000000000000` | T | none |
| E190 | `(-1 << 63) == (-9223372036854775807 - 1)` | T | none |
| E191 | `(-2 << 63) == 0` | T | warning 1:9 integer overflow in preprocessor expression |
| E192 | `(-1 << 1) == -2` | T | none |
| E193 | `(2 << 62) == (-9223372036854775807 - 1)` | T | warning 1:8 integer overflow in preprocessor expression |
| E194 | `(0x4000000000000000u << 1) == 0x8000000000000000u` | T | none |
| E195 | `(0x8000000000000000u << 1) == 0` | T | warning 1:26 integer overflow in preprocessor expression |
| E196 | `(18446744073709551615u + 1) == 0` | T | none |
| E197 | `(0u - 1) == 18446744073709551615u` | T | none |
| E198 | `(18446744073709551615u * 2) == 18446744073709551614u` | T | none |
| E199 | `(-1 + 0u) == 18446744073709551615u` | T | warning 1:9 left side of operator converted from negative value to unsigned: -1 to 18446744073709551615 |
| E200 | `(-6 / 2u) == 9223372036854775805` | T | warning 1:9 left side of operator converted from negative value to unsigned: -6 to 18446744073709551610 |
| E201 | `(-1 & 0u) == 0` | T | warning 1:9 left side of operator converted from negative value to unsigned: -1 to 18446744073709551615 |
| E202 | `(1 ? -1 : 0u) == 18446744073709551615u` | T | none |
| E203 | `1 ? 0 : 1 ? 1 : 1` | F | none |
| E204 | `0 ? 1 : 0 ? 2 : 0` | F | none |
| E205 | `2 - 1 - 1 == 0` | T | none |
| E206 | `8 / 2 / 2 == 2` | T | none |
| E207 | `1 << 1 << 1 == 4` | T | none |
| E208 | `2 * 3 % 4 == 2` | T | none |
| E209 | `1 - 2 + 3 == 2` | T | none |
| E210 | `-1 - -1 == 0` | T | none |
| E211 | `!1 + 1 == 1` | T | none |
| E212 | `~1 + 2 == 0` | T | none |
| E213 | `1 + 2 << 3 == 24` | T | none |
| E214 | `(1 << 2 < 5) == 1` | T | none |
| E215 | `(1 < 2 == 1) == 1` | T | none |
| E216 | `1 == 1 & 2` | F | none |
| E217 | `(1 & 3 ^ 2) == 3` | T | none |
| E218 | `(2 ^ 3 \| 4) == 5` | T | none |
| E219 | `1 \| 0 && 0` | F | none |
| E220 | `1 && 0 \|\| 1` | T | none |
| E221 | `0 \|\| 1 ? 2 : 0` | T | none |
| E222 | `1 ? 0 : 1 \|\| 1` | F | none |
| E223 | `2 + 3 * 4 - 5 == 9` | T | none |
| E224 | `(2 + 3) * (4 - 5) == -5` | T | none |
| E225 | `- 2 * 3 == -6` | T | none |
| E226 | `!0 * 2 == 2` | T | none |
| E227 | `~0 * 2 == -2` | T | none |
| E228 | `1 ? 2 ? 0 : 1 : 1` | F | none |
| E229 | `0 && 9223372036854775808` | F | none |
| E230 | `0 ? 18446744073709551616 : 1` | T | none |
| E231 | `1 \|\| 18446744073709551616` | T | none |
| E232 | `0 && 08` | F | (the existing diagnostic of the number or literal parser; see above) |
| E233 | `0 && 12abc` | F | (the existing diagnostic of the number or literal parser; see above) |
| E234 | `1 ? 1 : 9223372036854775808` | T | none |
| E235 | `0 && 'ab'` | F | warning 1:10 multi-character character constant |
| E236 | `0 && '\q'` | F | (the existing diagnostic of the number or literal parser; see above) |
| E237 | `'\u00e9'` | F | error 1:5 character too large for enclosing character literal type |
| E238 | `'\303\251' == 50089` | T | warning 1:5 multi-character character constant |
| E239 | `'\u00e9' == 233` | F | error 1:5 character too large for enclosing character literal type |
| E240 | `0b10` | F | (the existing diagnostic of the number or literal parser; see above) |
| E241 | `'\101' == 65` | T | none |
| E242 | `'\x' == 0` | F | (the existing diagnostic of the number or literal parser; see above) |
| E243 | `'\400'` | F | (the existing diagnostic of the number or literal parser; see above) |
| E244 | `'\xfff'` | F | (the existing diagnostic of the number or literal parser; see above) |
| E245 | `'a' == 'a'` | T | none |
| E246 | `'\'' == 39` | T | none |
| E247 | `'"' == 34` | T | none |
| E248 | `'\\' == 92` | T | none |
| E249 | `'ab' == 'a' * 256 + 'b'` | T | warning 1:5 multi-character character constant |
| E250 | `1 << 2 << 1 == 8` | T | none |
| E251 | `0 && 0 \|\| 1` | T | none |
| E252 | `(1 ^ 1 \| 1) == 1` | T | none |
| E253 | `1 \|\| 1 ? 0 : 1` | F | none |
| E254 | `-2 + 3 == 1` | T | none |
| E255 | `(1 ? -1 : 18446744073709551616) < 0` | F | none |
| E256 | `0 && 18446744073709551616abc` | F | (the existing diagnostic of the number or literal parser; see above) |

Table M, with lines before the expression line (the expression is on the line after them, so its line number is the number of lines before plus one). These are Clang's results, adjusted where the spec differs: M47 and M48 are `F` (an error of macro expansion while the directive's tokens are read makes the condition false, although the tokens that remain, `+ 1`, are a true expression); M49 has no note (the token is an argument the user wrote); M55 has the two notes this compiler gives a token made by `#`; M57 has the number parser's diagnostic. M44 is a directive whose line continues after a block comment that holds a new-line.

| # | Lines before | Expression | Branch | Diagnostics |
|---|---|---|---|---|
| M1 | `#define A 1` | `A` | T | none |
| M2 | `#define F(x) x` | `F(3) == 3` | T | none |
| M3 | `#define E` | `E` | F | error 2:6 expected value in expression |
| M4 | `#define E` | `E 1` | T | none |
| M5 | `#define F(x) x` | `F` | F | none |
| M6 | `#define F(x) x` | `F(1` | F | error 2:5 unterminated function-like macro invocation / note 1:9 macro 'F' defined here / error 2:8 expected value in expression |
| M7 | `#define F(x) x` | `F + 1` | T | none |
| M8 | `#define A 1` | `defined A` | T | none |
| M9 | `#define A 1` | `defined(A)` | T | none |
| M10 | `#define A 1` | `defined ( A )` | T | none |
| M11 | `#define A 1` | `!defined A` | F | none |
| M12 | none | `defined A` | F | none |
| M13 | none | `defined(A) \|\| defined B` | F | none |
| M14 | `#define F(x) x` | `defined F` | T | none |
| M15 | `#define A 1` | `defined(A) && A == 1` | T | none |
| M16 | `#define A 0` | `defined A && A` | F | none |
| M17 | none | `defined` | F | error 1:12 macro name missing |
| M18 | none | `defined(` | F | error 1:13 macro name missing |
| M19 | none | `defined(A` | F | error 1:14 missing ')' after 'defined' / note 1:12 to match this '(' |
| M20 | none | `defined 3` | F | error 1:13 macro name must be an identifier |
| M21 | none | `defined()` | F | error 1:13 macro name must be an identifier |
| M22 | none | `defined(A B)` | F | error 1:15 missing ')' after 'defined' / note 1:12 to match this '(' |
| M23 | none | `defined A B` | F | error 1:15 token is not a valid binary operator in a preprocessor subexpression |
| M24 | none | `defined defined` | F | none |
| M25 | `#define D defined(A)` / `#define A 1` | `D` | T | warning 3:5 macro expansion producing 'defined' has undefined behavior / note 1:11 expanded from macro 'D' |
| M26 | `#define D defined A` | `D` | F | warning 2:5 macro expansion producing 'defined' has undefined behavior / note 1:11 expanded from macro 'D' |
| M27 | `#define DF(x) defined(x)` / `#define A 1` | `DF(A)` | F | error 3:8 macro name must be an identifier / note 2:11 expanded from macro 'A' |
| M28 | `#define A B` / `#define B 2` | `A == 2` | T | none |
| M29 | `#define OP +` | `1 OP 2 == 3` | T | none |
| M30 | `#define LP (` | `LP 1 )` | T | none |
| M31 | `#define A 1 +` | `A` | F | error 2:6 expected value in expression |
| M32 | `#define A 1 +` | `A 2` | T | none |
| M33 | `#define A (1` | `A` | F | error 2:6 expected ')' in preprocessor expression / note 2:5 to match this '(' / note 1:11 expanded from macro 'A' |
| M34 | `#define A 1/0` | `A` | F | error 2:5 division by zero in preprocessor expression / note 1:12 expanded from macro 'A' |
| M35 | `#define A 1/0` | `0 && A` | F | none |
| M36 | `#define BIG 9223372036854775807` | `BIG + 1` | T | warning 2:9 integer overflow in preprocessor expression |
| M37 | `#define F(x) (x)` | `F(1) + F(2) == 3` | T | none |
| M38 | `#define F(x, y) x y` | `F(1, + 2) == 3` | T | none |
| M39 | `#define F(x) x` | `F(defined) A` | F | warning 2:7 macro expansion producing 'defined' has undefined behavior |
| M40 | `#define A 1` / `#define ID(x) x` | `ID(defined A)` | F | error 3:16 macro name must be an identifier / note 1:11 expanded from macro 'A' |
| M41 | `#define EMPTY` | `EMPTY 1 EMPTY` | T | none |
| M42 | `#define X(a) a` | `X` | F | none |
| M44 | `#define F(x) x` | `F(1 /* (new-line) */ )` | T | none |
| M45 | `#define D defined` / `#define A 1` | `D A` | T | warning 3:5 macro expansion producing 'defined' has undefined behavior / note 1:11 expanded from macro 'D' |
| M46 | `#define D defined` | `D (A)` | F | warning 2:5 macro expansion producing 'defined' has undefined behavior / note 1:11 expanded from macro 'D' |
| M47 | `#define F(a, b) 1` | `F(1) + 1` | F | error 2:8 too few arguments provided to function-like macro invocation / note 1:9 macro 'F' defined here |
| M48 | `#define F(a) 1` | `F(1, 2) + 1` | F | error 2:10 too many arguments provided to function-like macro invocation / note 1:9 macro 'F' defined here |
| M49 | `#define F(a) a` | `F(1) F(2)` | F | error 2:12 token is not a valid binary operator in a preprocessor subexpression |
| M50 | `#define ONE 1` / `#define F(x) (x + ONE)` | `F(F(1)) == 3` | T | none |
| M51 | `#define A defined(B)` / `#define B` | `A && 1` | T | warning 3:5 macro expansion producing 'defined' has undefined behavior / note 1:11 expanded from macro 'A' |
| M52 | `#define NOT !` | `NOT 0` | T | none |
| M53 | `#define Q ?` / `#define C :` | `1 Q 2 C 0` | T | none |
| M54 | `#define CAT(a, b) a ## b` | `CAT(1, 0) == 10` | T | none |
| M55 | `#define STR(x) #x` | `STR(a)` | F | error 2:5 invalid token at start of a preprocessor expression / note 1:16 expanded from macro 'STR' / note expanded from here (at the text `"a"` in `<scratch space>`) |
| M56 | `#define X 'ab'` | `X == 24930` | T | warning 2:5 multi-character character constant / note 1:11 expanded from macro 'X' |
| M57 | `#define X 08` | `0 && X` | F | (the existing diagnostic of the number parser, at the use of `X`, with the note `expanded from macro 'X'`) |
| M58 | `#define Z 0` | `1 / Z` | F | error 2:7 division by zero in preprocessor expression |
| M59 | `#define Z 0` | `0 && 1 / Z` | F | none |

Rows added by the reviews (their sources and expected values are in the test file, labelled the same way): M60 to M66 (a malformed token that macro expansion reads and drops, from the directive's line and from a replacement list, with a control that stays valid), M67 and two test functions (the invalid paste, arguments nested too deeply and an expansion that is too large each make the condition false), E257 to E259 (`__VA_ARGS__`), E260 to E265 and E270 to E273 (unevaluated operands below the top level, and the end of an unevaluated operand), E266 and E267 (a four-character constant with the top bit set; an octal escape of three digits followed by a digit), E268 and E269 (`>>` with a count of 2^32 or more). Also added: `test_expr_depth_boundary` (256 levels are accepted and the 257th is the error, for parentheses and for unary operators; 100 levels of parentheses each inside ten binary operators of rising precedence are accepted).

Also, as separate tests:
- `test_expr_depth`: 300 nested `(` around `1` gives the error `expression nested too deeply` and an invalid expression; 200 gives a valid true one. The same for 300 and 200 unary `-`, for `1 ? 1 :` repeated 300 and 200 times before a final `1`, and for `1 ? ` repeated 300 and 200 times before `1` and as many ` : 1`. A sum of 20,000 terms `1 + 1 + ...` is valid: a chain of binary operators does not nest.
- `ParseHostInt_parseAllowTooLarge()` in `tests/unit/test_parsehostint.c`: `18446744073709551616` sets the flag and reports nothing; `18446744073709551615` does not set it; a malformed constant (`08`, `12abc`) is reported as by `ParseHostInt_parse()`, also when it is malformed after the digit where the value overflows (`18446744073709551616abc`); `ParseHostInt_parse()` still reports a too-large constant exactly as before, with the same range (its existing tests pass unedited).
- `test_expr_warning_ids`: each of the five warnings is silenced by its own warning ID set to `WARN_STATE_DISABLED` and by no other.
- `test_expr_ranges`: for `1 / 0`, `(1`, `1 2`, `defined(A` and `9223372036854775807 + 1`, the range of each diagnostic: the token it is located at.

- [ ] **Step 2: Run** the build. Expected: a compile error for `PP_evalCondition`.
- [ ] **Step 3: Implement** the directive mode of the token source, the evaluator and the warning IDs.
- [ ] **Step 4: Run** `all_tests pp` in the debug and sanitizer builds, and the FileCheck tests. Expected: PASS, no sanitizer report.
- [ ] **Step 5: Commit** `PP: Evaluate #if expressions`.

---

### Task 2: The conditional directives

**Files:**
- Create: `src/PPCond.c` (add to `src/CMakeLists.txt`), `tests/unit/test_pp_cond.c` (register as `pp_cond`)
- Modify: `src/PPDirective.c` (the dispatcher), `src/PPInternal.h`, `src/PP.h`, `src/PP.c`, `tests/unit/test_pp_directives.c` (its case that expects `invalid preprocessing directive` for `#if 1` now gets `unterminated conditional directive`; `#include` or `#pragma` can take its place as the invalid directive)

**Interfaces:**
- Consumes: `PP_evalCondition()` (Task 1), `PPLex_setQuietLiterals()`.
- Produces, in `src/PPInternal.h`: the functions of `src/PPCond.c` that the dispatcher and the token source call: one that executes a conditional directive given its name token, one that reports and discards the conditionals still open at the end of a buffer, one that discards them without reporting. `PP` gets the stack of open conditionals and the index of the first one that belongs to the active buffer.

Decisions:
- `PP_readSource()` reports the open conditionals the first time it gets `TOK_EOF` from the lexer; `PP_stop()` discards them silently.
- Skipping reads lines from the lexer directly, with `PPLex_setQuietLiterals()` on for the duration and off again on every way out, including the end of the buffer. (Added by the reviews: it is also off while an `#elif` is evaluated and while the rest of the line of an `#else` or `#endif` of a conditional that is not nested in a skipped group is read.)
- A directive in a skipped group is recognised only if its name is one of the six; `#if`, `#ifdef` and `#ifndef` push an entry marked as nested in a skipped group.

- [ ] **Step 1: Write the failing tests** in `tests/unit/test_pp_cond.c` with `checkDiagsOutput()` (without comparing ranges, as explained above). (As built: the file has its own `check()` over the fixture's description of the diagnostics, and two more tables besides S: conditionals among macro arguments, and details such as the extra-tokens warnings in each role, CR LF and a last line without a new-line.)

Table S: whole sources (`/` separates lines; every source ends with a new-line unless the row says otherwise). Adjusted from Clang: S30 also has the lexer's unterminated-comment diagnostics before the unterminated conditional (take their exact form from the lexer's own test); S42 has only the error.

| # | Source | Diagnostics | Output |
|---|---|---|---|
| S1 | `#ifdef A` / `a` / `#endif` / `b` | none | `b $` |
| S2 | `#define A` / `#ifdef A` / `a` / `#else` / `x` / `#endif` | none | `a $` |
| S3 | `#ifndef A` / `a` / `#else` / `x` / `#endif` | none | `a $` |
| S4 | `#define A` / `#ifndef A` / `a` / `#else` / `x` / `#endif` | none | `x $` |
| S5 | `#if 1` / `a` / `#if 0` / `b` / `#else` / `c` / `#if 1` / `d` / `#endif` / `#endif` / `e` / `#endif` / `f` | none | `a $ c $ d $ e $ f $` |
| S6 | `#if 0` / `a` / `#elif 1` / `b` / `#elif 1` / `c` / `#else` / `d` / `#endif` | none | `b $` |
| S7 | `#if 1` / `a` / `#elif 1/0` / `b` / `#else` / `c` / `#endif` | none | `a $` |
| S8 | `#if 0` / `a` / `#elif 0` / `b` / `#else` / `d` / `#endif` | none | `d $` |
| S9 | `#if 0` / `a` / `#elif 0` / `b` / `#endif` / `z` | none | `z $` |
| S10 | `#else` / `x` | error 1:2 #else without #if | `x $` |
| S11 | `#endif` / `x` | error 1:2 #endif without #if | `x $` |
| S12 | `#elif 1` / `x` | error 1:2 #elif without #if | `x $` |
| S13 | `#if 1` / `a` / `#else` / `b` / `#else` / `c` / `#endif` / `d` | error 5:2 #else after #else | `a $ d $` |
| S14 | `#if 0` / `a` / `#else` / `b` / `#else` / `c` / `#endif` / `d` | error 5:2 #else after #else | `b $ d $` |
| S15 | `#if 0` / `a` / `#else` / `b` / `#elif 1` / `c` / `#endif` / `d` | error 5:2 #elif after #else | `b $ d $` |
| S16 | `#if 1` / `a` / `#else` / `b` / `#elif 1` / `c` / `#endif` / `d` | error 5:2 #elif after #else | `a $ d $` |
| S17 | `#if 1` / `a` | error 1:2 unterminated conditional directive | `a $` |
| S18 | `#if 1` / `#ifdef X` / `#else` / `a` | error 2:2 unterminated conditional directive / error 1:2 unterminated conditional directive | `a $` |
| S19 | `#if 0` / `a` | error 1:2 unterminated conditional directive | empty |
| S20 | `#ifdef` / `a` / `#else` / `b` / `#endif` | error 1:7 macro name missing | `b $` |
| S21 | `#ifdef 3` / `a` / `#else` / `b` / `#endif` | error 1:8 macro name must be an identifier | `b $` |
| S22 | `#ifndef` / `a` / `#else` / `b` / `#endif` | error 1:8 macro name missing | `b $` |
| S23 | `#define A` / `#ifdef A B` / `a` / `#endif` | warning 2:10 extra tokens at end of #ifdef directive | `a $` |
| S24 | `#ifndef A B C` / `a` / `#endif` | warning 1:11 extra tokens at end of #ifndef directive | `a $` |
| S25 | `#if 0` / `a` / `#else junk` / `b` / `#endif junk` / `c` | warning 3:7 extra tokens at end of #else directive / warning 5:8 extra tokens at end of #endif directive | `b $ c $` |
| S26 | `#if 1 +` / `a` / `#elif 1` / `b` / `#else` / `c` / `#endif` | error 1:8 expected value in expression | `b $` |
| S27 | `#if 1 +` / `a` / `#else` / `c` / `#endif` | error 1:8 expected value in expression | `c $` |
| S28 | `#if 0` / `'unterminated` / `"also` / `#bogus` / `#define X 1` / `#undef Y` / `#error no` / `#if garbage ( (` / `#elif` / `#else` / `#endif` / `#else` / `b` / `#endif` / `X` | none | `b $ X $` |
| S29 | `#if 0` / `/* #endif` / `*/ a` / `#endif` / `b` | none | `b $` |
| S30 | `#if 0` / `/* never` | the lexer's unterminated-comment diagnostics / error 1:2 unterminated conditional directive | empty |
| S31 | `#define F(x) [x]` / `F(1` / `#if 0` / `2` / `#else` / `3` / `#endif` / `)` | none | `[ 1 3 ] $` |
| S32 | `#if 1 && \` / ` 1` / `a` / `#endif` | none | `a $` |
| S33 | `#if 1` / `#else` / `#if garbage ( (` / `#endif` / `#endif` / `x` | none | `x $` |
| S34 | `#if 1` / `a` / `#elif garbage ( (` / `b` / `#endif` | none | `a $` |
| S35 | `#if 0` / `#if 1` / `a` / `#else` / `b` / `#endif` / `#else` / `c` / `#endif` | none | `c $` |
| S36 | `#if 0` / `#if 1` / `#else junk` / `#endif junk` / `#endif` / `x` | none | `x $` |
| S37 | `#if 0` / `#if 0` / `#else` / `#else` / `#endif` / `#elif 1` / `b` / `#endif` | error 4:2 #else after #else | `b $` |
| S38 | `#if 0` / `#if 0` / `#else` / `#elif 1` / `#endif` / `#endif` / `x` | error 4:2 #elif after #else | `x $` |
| S39 | `#ifdef defined` / `a` / `#endif` / `b` | none | `b $` |
| S40 | `#if 1` (no final new-line) | error 1:2 unterminated conditional directive | empty |
| S41 | `#if 1 // comment` / `a` / `#endif /* c */` | none | `a $` |
| S42 | `#endif extra` / `x` | error 1:2 #endif without #if | `x $` |
| S43 | `#if 1` / `#endif` / `#endif` / `x` | error 3:2 #endif without #if | `x $` |
| S44 | `  #  if 1` / ` a` / ` # endif` | none | `a $` |
| S45 | `#if 0` / `#include <x>` / `#pragma foo` / `#endif` / `a` | none | `a $` |
| S46 | `#if 1` / `#bogus` / `#endif` / `a` | error 2:2 invalid preprocessing directive | `a $` |
| S47 | `#if 0` / `#else` / `a` / `#endif` | none | `a $` |
| S48 | `#if 0` / `#elif` / `#endif` / `x` | error 2:6 expected value in expression | `x $` |
| S49 | `#if 1` / `#elif` / `#endif` / `x` | none | `x $` |
| S50 | `#if 0` / `#elif 1 +` / `a` / `#else` / `b` / `#endif` | error 2:10 expected value in expression | `b $` |
| S51 | `#ifdef A` / `#elif 1` / `b` / `#endif` | none | `b $` |
| S52 | `#if 0` / `#ifdef` / `#endif` / `#endif` / `x` | none | `x $` |
| S53 | `#if 1` / `#if 1` / `#if 1` / `a` / `#endif` / `#endif` / `#endif` / `#endif` / `b` | error 8:2 #endif without #if | `a $ b $` |
| S54 | `#if 0` / `#` / `# 33` / `#line 5` / `#endif` / `__X__` | none | `__X__ $` |

Also:
- A sample of table E and table M through real directives: rows E1, E27, E30, E70, E72, E73 and M1, M6, M17, M25, M33, M34 as `#if EXPR` / `T` / `#else` / `F` / `#endif`, with the diagnostics of the tables and the output `T $` or `F $`.
- `test_skip_restores_lexer`: after a skipped group (one closed by `#endif`, and one that runs to the end of the buffer followed by a second buffer started with `PP_start()`), an unterminated character constant is reported again.
- `test_unterminated_once`: after the end of a buffer with an open conditional, further `PP_next()` calls return `TOK_EOF` and report nothing more; `PP_stop()` with an open conditional reports nothing, and a second buffer starts with an empty stack (`#endif` in it is `#endif without #if`).
- `test_cond_deep`: 10,000 nested `#if 1` closed by as many `#endif` gives no diagnostic.
- `test_skip_nul`: a NUL character between tokens in a skipped group gives the lexer's warning `null character ignored` (a source given with its length), and an unterminated character constant next to it gives nothing.

- [ ] **Step 2: Run** the build and `all_tests pp_cond`. Expected: failures with `invalid preprocessing directive`.
- [ ] **Step 3: Implement** `src/PPCond.c`, the dispatcher entries and the end-of-buffer hooks. Update the file comments of `src/PP.h` and `src/PPDirective.c` (what is implemented).
- [ ] **Step 4: Run** `all_tests pp` in the debug and sanitizer builds, the FileCheck tests, and `/tmp/dz-audit/verify.sh` in the foreground until it prints `VERIFY: ALL OK`.
- [ ] **Step 5: Commit** `PP: Conditional inclusion`.

---

### Task 3: FileCheck tests, tracker, measurement

**Files:**
- Create: `tests/filecheck/pp-cond-output.check.c`, `tests/filecheck/pp-cond-errors.check.c`, `tests/filecheck/pp-cond-macro-diag.check.c`
- Tracker: a comment on `dz` issue `01a25896-9379`

- [ ] **Step 1: Write the FileCheck tests**, anchored with `{{^}}...{{$}}` as `tests/filecheck/macro-diag-body.check.c` does:
  - `pp-cond-output.check.c` (`-E`): a file with taken and skipped groups, nested, with `#elif`; check the exact output lines and the line markers that `-E` prints after skipped lines.
  - `pp-cond-errors.check.c` (`-E`): the rendered form (message line, source line, marker line) of `#else without #if`, `#else after #else`, `unterminated conditional directive`, `expected value in expression`, `division by zero in preprocessor expression`, the missing `)` with its note, and the extra-tokens warning of `#endif`.
  - `pp-cond-macro-diag.check.c`: rows M33 and M34 rendered: the first line at the use of the macro, the note `expanded from macro 'A'` at the definition.
- [ ] **Step 2: Run** the FileCheck tests. Expected: PASS (the behaviour exists since Task 2); prove each file can fail by breaking one expectation.
- [ ] **Step 3: Measure.** Release build (`cmake --build /tmp/dz-audit/build-gcc-Release --target subc`). On `/tmp/ppbench/macro.c` and `/tmp/ppbench/plain.c`: `-E` and `-c`, best of 7, max RSS in MiB, against the numbers before this work (macro.c `-E` 1.52 s / 177.8 MiB, `-c` 1.18 s; plain.c `-E` 0.68 s, `-c` 0.17 s); from inside `/tmp/ppbench` (in a subshell), `-E` of both must be byte-identical to `macro.old` and `plain.old`. Then generate under `/tmp/ppbench` a conditional-heavy input (200,000 lines: `#if`/`#elif`/`#else`/`#endif` groups with arithmetic and `defined` conditions over a few macros, half of the lines in skipped groups) and compare `-E` time with `clang -E` and `gcc -E` on it, and the output lines with `gcc -E -P` after removing line markers and blank lines. Report the tables. A slowdown beyond noise on the two existing inputs is a finding: report it and stop.
- [ ] **Step 4: Tracker.** `dz comment 01a25896-9379 -m "..."`: conditional inclusion is done (run `dz help agents` first). The issue stays open.
- [ ] **Step 5: Commit** `tests, dz: Conditional inclusion: rendered output and tracker`.
