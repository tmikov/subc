#ifndef DECLDUMP_H
#define DECLDUMP_H

/// \file DeclDump.h
/// DeclDump - the text dump of the declarations of a parsed translation unit, for tests (the
/// driver's -Xsubc-dump-decls).
///
/// The format is line-based, two spaces of indentation per level. One line per file-scope
/// declaration, in source order, redeclarations included; the declarations sema made itself
/// (the built-in typedefs, implicit functions) are left out, and so are the constants of an
/// enumeration, which are listed under its definition:
///
///     <kind> <name|(unnamed)> '<type>' [<storage>] <linkage> [<definition>] [invalid]
///         [<attributes>] <line>:<col> [<layout>]
///
/// (on one line). `<kind>` is `typedef`, `var`, `function`, `struct`, `union`, `enum`,
/// `enum-const` (only one that no enumeration lists, followed by `= <value>`) or
/// `static-assert`; the type is quoted as Clang quotes it in diagnostics, `aka` included, and
/// is for a typedef the type it stands for. `<storage>` is `extern` or `static`; `<linkage>`
/// `external`, `internal` or `none`; `<definition>` `definition` or `tentative` (the object
/// whose tentative definitions the end of the translation unit completed shows its completed
/// type), neither for a redefinition, which is not one. `invalid` is there where Clang's
/// declaration is invalid. `<attributes>` are what changes layout or the symbol: `packed`,
/// `aligned=N` (the larger of `aligned` and `_Alignas`), `asm="name"` (`"`, `\` and non-printable
/// bytes escaped). The line and the column are those of the name, without a file name.
///
/// `<layout>` is `size=N align=N` in bytes, for an object or a typedef of a complete type (the
/// alignment of an object is the one its attributes give it; an array with an error in its bound,
/// which prints as it is written, or `[]`, has none) and for the definition of a
/// structure, a union or an enumeration; a declaration of a tag that is nowhere defined says
/// `incomplete`. Under a definition, indented:
///
///     member <name|(anonymous)|(unnamed bit-field)> '<type>' offset=N [invalid]
///     member <name|(unnamed bit-field)> '<type>' bit-offset=N width=W [invalid]
///     enum-const <name> '<type>' = <value> [invalid]
///
/// The members of an anonymous member are indented under it, and all offsets are from the start
/// of the structure or union of the definition. They are listed there only: the line of the
/// definition of the anonymous member's type has no members under it, so that nested anonymous
/// members are listed once. Under a function its parameters:
/// `param <name|(unnamed)> '<type>' [invalid]`, those of its type, unnamed, where the
/// declaration writes none (`F f;` after `typedef int F(int);`).
///
/// The initializer of an object is indented under it: `init <expr>` for an expression
/// (`init <recovery-expr>(...)` for an initializer that an error leaves unchecked, or that could
/// not be converted), `string <literal> length=N` for a string literal that initializes an array
/// (N the characters copied), `init-list '<type>'` for a list, and `update` for a subobject
/// initialized whole and then in part: under it the whole initializer, then the list of the
/// changes, `update elided` if they began with an item whose braces are elided
/// (Init::u.update.elided: Clang has the list alone; the whole initializer may then be an
/// `update` too, or a list left of one); `atomic '<type>'` for an atomic object initialized by a
/// list or an update, which is under it. Under a list, its subobjects in layout order, each with a
/// prefix: `[i]` (`[i...j]` for consecutive elements that hold one node, as those of a GNU range)
/// in an array or a complex value, `.name` (`.(anonymous)`) in a structure or union, none for a
/// braced scalar. A hole, zero, is shown only between subobjects that are initialized, consecutive
/// ones at once: `[i...j] zero`, `.a zero`, `.a...c zero`. A hole of a list of changes keeps the
/// value and is not shown. A list among the changes that keeps nothing of the value (braces, or a
/// union whose member changed) ends its line in `from zero`: what is not under it is zero.
///
/// A node that several places of the initializers hold (Init_isShared()) is written once: its
/// first line ends in `#N`, N counting from 1 in the dump, and every later place says only
/// `-> #N`. A list inside another one, or the changes of an update, that holds such a node is
/// numbered too. Consecutive subobjects of a structure or an array that hold what the same ones
/// of a numbered list #K of the same type hold, node for node and hole for hole, are one line:
/// `.a...e as in #K`, `[i...j] as in #K`. Every other subobject has its own line. So a list that
/// differs from an earlier one in a few places costs a few lines, not one for each subobject.
///
#include "Sema.h"
#include "StringBuffer.h"

/// Append the dump of the translation unit \p s has parsed to \p out.
///
/// \param s The state, after Sema_actOnEndOfTranslationUnit() (must not be NULL).
/// \param out Receives the text (initialized, must not be NULL).
void DeclDump_print(Sema *s, StringBuffer *out);

#endif // DECLDUMP_H
