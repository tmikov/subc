---
id: 01a2ca68-dd69-7bad-aa16-f5acbe7e314d
title: "Sema: a reference to a structure with 'unavailable' or 'deprecated' is
  no declaration of its own"
type: bug
status: open
resolution: null
component: project
assignee: null
created: 2026-12-31T04:43:19.785Z
creator: Tzvetan Mikov <tmikov@gmail.com>
---

Clang 18.1.3 and 23.1.4 are the same in both.

1. `struct S { int m; }; struct __attribute__((unavailable)) S;` (`enum`, `union`; also `struct __attribute__((unavailable)) S *p;`): `attribute declaration must precede definition` with the note `previous definition is here`, as for `deprecated`. subc drops the attribute without a word: attrsAfterDefinition() in SemaAttrTag.c has the condition, on TAG_ATTR_UNAVAILABLE, that keeps it silent.

2. A reference to a structure or union with attributes, `struct S; struct __attribute__((unavailable("ref"))) S *p;`, is a declaration of the scope it is in in Clang, a RecordDecl of its own that has the attributes and that later uses in the scope find; after the end of the block the earlier one is found again:

    struct C;
    void f(void) { struct __attribute__((unavailable("inner"))) C *p; struct C *q; }  // 'C' is unavailable: inner, at both
    struct C *pc;                                                                    // nothing

   Sema_actOnTag() gives the earlier declaration back, and the attributes are lost once they are checked. The dump of the trees has no node for it either. An enumeration ignores them, as in Clang.

## Log

- 2026-12-31T04:43:19.785Z  Tzvetan Mikov <tmikov@gmail.com>  created
- 2026-12-31T18:49:14.839Z  Tzvetan Mikov <tmikov@gmail.com>  comment
    Item 1 is done: 'unavailable' after the definition is warned about like the others. Item 2 is open. Now that uses are reported it also shows in the note: after 'struct __attribute__((unavailable)) S; struct __attribute__((unavailable)) S *p;' Clang's note is at the second S, subc's at the first; and a structure that only a reference marks is not reported. No use is reported that Clang does not report.
- 2027-01-01T03:22:09.169Z  Tzvetan Mikov <tmikov@gmail.com>  comment
    2027-01-01, measured again with Clang 18.1.3, x86-64 Linux, `-fsyntax-only -ferror-limit=0`. Item 1, with a structure, an enumeration, a union and with `*p` after it, is the same in both. What is left is item 2, and the place of its note.
- 2027-01-01T03:22:10.622Z  Tzvetan Mikov <tmikov@gmail.com>  title: Sema: 'unavailable' and 'deprecated' of tags in two more places -> Sema: a reference to a structure with 'unavailable' or 'deprecated' is no declaration of its own
