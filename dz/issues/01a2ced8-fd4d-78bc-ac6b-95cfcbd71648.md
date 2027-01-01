---
id: 01a2ced8-fd4d-78bc-ac6b-95cfcbd71648
title: "Sema: no 'the pointer incremented by N refers past the last possible element'"
type: bug
status: open
resolution: null
component: project
assignee: null
created: 2027-01-01T01:24:16.845Z
creator: Tzvetan Mikov <tmikov@gmail.com>
---

Clang 18.1.3, x86-64 Linux, on by default, measured 2027-01-01:

    int *p;
    void f(void) { (void)(p + -5ul); (void)(p + 9223372036854775807ul); }

`the pointer incremented by -5 refers past the last possible element for an array in 64-bit address space containing 32-bit (4-byte) elements (max possible 4611686018427387904 elements)` at `p`, with the note `array 'p' declared here`, and the same of the second. subc says nothing. It is for a pointer to what has no known number of elements (CheckArrayAccess()); `p[-5ul]` and `a + -5ul` of an array have none.

## Log

- 2027-01-01T01:24:16.845Z  Tzvetan Mikov <tmikov@gmail.com>  created
