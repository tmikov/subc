---
id: 01a258b6-5b7d-7dfc-893b-dbb5cbdee8a2
title: "HostTypes/CompilerSupport: LIKELY doc, _Noreturn, naming and doc nits"
type: task
status: closed
resolution: fixed
component: HostTypes
assignee: null
created: 2026-12-09T02:51:15.709Z
creator: Tzvetan Mikov <tmikov@gmail.com>
---

- [doc] (C+X) LIKELY/UNLIKELY document "\return The value of expr" (src/CompilerSupport.h:20-21, 33-34), but the GCC/Clang versions return 0 or 1 (`__builtin_expect(!!(expr), ...)`) and the fallback returns expr unchanged, so LIKELY(2) is 1 or 2 depending on the compiler. Make the fallback `(!!(expr))` and document "1 if expr is nonzero". The test at tests/unit/test_host_types.c:198 ("keep the value") only uses boolean operands.
- [doc] (X) The HOSTMAX_DIV_OVERFLOW comment (src/HostTypes.h:291) says INT_MIN; the checks (:307, :350) use INT64_MIN.
- [simplicity] (C) COMPILER_NORETURN (CompilerSupport.h:90-100, one use in StringBuffer.c:29) duplicates C11 `_Noreturn` and expands to nothing on other compilers, including subc itself. Use `_Noreturn`.
- [cleanliness] (C) The functions are snake_case (hostmax_from_int, ...), which CodingStyle.md allows only for numeric typedefs. Either record the exception for the host*_t helpers or rename.
- [cleanliness] (C+X) formatChecked in tests/unit/test_host_types.c:31-35 has a doc-comment on both the declaration and the definition.

Found by the second library audit (2026-12-09). (C) = Claude audit, (X) = Codex review, (C+X) = both.

## Log

- 2026-12-09T02:51:15.709Z  Tzvetan Mikov <tmikov@gmail.com>  created
- 2026-12-09T04:47:24.135Z  Tzvetan Mikov <tmikov@gmail.com>  status: open -> closed (fixed)
    LIKELY/UNLIKELY fallback now (!!(expr)) and documented as returning 1 if expr is nonzero, else 0 (test with a non-boolean operand; fallback checked by hand with __GNUC__ undefined: 2 before, 1 after). HOSTMAX_DIV_OVERFLOW doc says INT64_MIN. COMPILER_NORETURN removed; StringBuffer.c uses C11 _Noreturn. Recorded the snake_case exception for the host*_t helpers in doc/CodingStyle.md instead of renaming. formatChecked in test_host_types.c has one doc-comment.
