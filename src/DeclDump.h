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
/// declaration is invalid. `<attributes>` are what changes layout or the symbol, or what calls and
/// scopes do with it: `packed`, `pure`, `const` and `warn_unused_result` (the marks of Decl, also
/// those a builtin has), `cleanup=<function>`, `aligned=N` (the larger of `aligned` and
/// `_Alignas`), `asm="name"` (`"`, `\` and non-printable bytes escaped). The line and the column
/// are those of the name, without a file name.
///
/// `<layout>` is `size=N align=N` in bytes, for an object or a typedef of a complete type (the
/// alignment of an object is the one its attributes give it; an array with an error in its bound,
/// which prints as it is written, or `[]`, has none) and for the definition of a
/// structure, a union or an enumeration; a declaration of a tag that is nowhere defined says
/// `incomplete`. Under a definition, indented:
///
///     member <name|(anonymous)|(unnamed bit-field)> '<type>' offset=N [invalid]
///     [warn_unused_result] member <name|(unnamed bit-field)> '<type>' bit-offset=N width=W
///     [invalid] enum-const <name> '<type>' = <value> [invalid]
///
/// The members of an anonymous member are indented under it, and all offsets are from the start
/// of the structure or union of the definition. They are listed there only: the line of the
/// definition of the anonymous member's type has no members under it, so that nested anonymous
/// members are listed once. Under a function its parameters:
/// `param <name|(unnamed)> '<type>' [invalid] [warn_unused_result]`, those of its type, unnamed,
/// where the declaration writes none (`F f;` after `typedef int F(int);`).
///
/// What the declaration of an object or a typedef of variably modified type evaluates where it is
/// reached is under it, first, in the order in which it does: `bound <expr>` for the bound of an
/// array of variable length, `typeof <expr>` for the operand of a `__typeof__` (see
/// Type_typeofOperand()), as Expr_print() writes them; what a typedef name in the type stands for
/// is under the declaration of that name alone. Under a parameter of a function whose body was
/// parsed is what its type as written (Decl::u.param.writtenType) evaluates at the entry.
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
/// The body of a function, if it was parsed (see Parser_setParseBodies()), is under its parameters:
/// a line for each statement, those in it (but for a label's) indented under it, ending in `error`
/// if something in it was lost to an error (Stmt::hasError):
///
///     compound
///     null
///     expr <expr>
///     if <expr>              its statement under it, then `else` and the other one
///     while <expr>
///     do                     its body under it, then the line `while <expr>`
///     for                    under it `init <expr>`, `cond <expr>`, `step <expr>`, those that are
///                            there, and its body; the declarations are under `init`
///     switch <expr>          its body under it
///     case <expr> [= <value>] -> switch <line>:<col>
///                            the value converted, then its `switch`; the statement it is on is
///                            the next line, not indented under it: labels may be many
///     default -> switch <line>:<col>
///     label <name>           the statement it is on is the next line too
///     goto <name> [-> label <line>:<col>]
///     break -> <stmt> <line>:<col>
///     continue -> <stmt> <line>:<col>
///     return [<expr>]
///     decl                   the declarations under it, as those of the file scope
///
/// `<expr>` is the expression as written and its type, then the implicit conversions of the whole
/// of it, the innermost first, each with Clang's name for it and the type it gives: `c 'char'
/// <LValueToRValue 'char'> <IntegralCast 'int'>`. One whose type is not known because of an error
/// is
/// `<recovery-expr>(c) unchecked`. `null` is also what stands for a statement an error left nothing
/// of, which has `error` then, and for none after a label at the end of a block. The initializers
/// of a body are numbered from 1 again. `<stmt>` is `while`, `do`, `for` or `switch`, and its
/// place.
#include "Sema.h"
#include "StmtDump.h"
#include "StringBuffer.h"

/// Append the dump of the translation unit \p s has parsed to \p out.
///
/// \param s The state, after Sema_actOnEndOfTranslationUnit() (must not be NULL).
/// \param bodies The bodies of its functions, or NULL to leave them out.
/// \param out Receives the text (initialized, must not be NULL).
void DeclDump_print(Sema *s, BodyDump *bodies, StringBuffer *out);

#endif // DECLDUMP_H
