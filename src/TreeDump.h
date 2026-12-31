#ifndef TREEDUMP_H
#define TREEDUMP_H

/// \file TreeDump.h
/// TreeDump - the typed trees of a translation unit as text, a line for each node, named as Clang
/// names the nodes of its AST: for a script that compares them with what `clang -ast-dump=json`
/// gives. The driver writes it with the hidden option `-Xsubc-dump-trees`.
///
/// ## The text
///
/// The first line is `trees`, the last one
///
///     end<TAB>functions=N<TAB>declarations=N<TAB>nodes=N
///
/// with the number of functions whose body is in it, of the lines of depth 0, and of all the lines
/// between the first and the last. After an error there is no text at all. A line between them is a
/// node, its parts separated by a tab:
///
///     DEPTH<TAB>KIND<TAB>KEY=VALUE<TAB>KEY=VALUE...
///
/// (a KEY ends at its first `=`; a VALUE may have more of them, or be empty).
/// The children of a node follow it, one level deeper, in the order of the source (those of an
/// initializer list in the order of what they initialize). KIND is Clang's name of the node. A
/// child that is not there is a line too, with the KIND `null` and no key: what each kind has as
/// children is below. In a value `\` is `\\`, and every byte that is not a printable ASCII
/// character, a tab, a newline and a NUL among them, is `\xHH`; a space is itself. A key that
/// answers yes or no is there, with the value 1, if the answer is yes. Numbers are decimal but
/// where it is said.
///
/// ## Types
///
/// `type=` is the spelling of a type as written (QualType_print()), `desugared=` that without its
/// outermost typedefs and `typeof`s (QualType_printDesugared()), there if it differs. The types of
/// the declarations of file scope are those they have at the end of the translation unit, those of
/// a body what they are at its end.
///
/// ## Numbers of declarations
///
/// `decl=` is a number for each entity: all declarations of an object, a function, a typedef name
/// or a tag have the same one, in blocks too; each member of a structure or union has one, and a
/// label has one as well (`label=`). A number may stand for a declaration that has no line: a
/// builtin function, a member of a built-in record (`gp_offset`), or a tag, a member or an
/// enumerator declared in the parameters of a declared function or, in a body, in a type name (`AA`
/// of `(enum { AA })1; AA;`).
///
/// ## Declarations
///
/// Those of depth 0 are the declarations of the file scope in the order of the source, each
/// redeclaration too, but not those sema made itself; the tags declared in the declaration list of
/// a function definition (`int f(a) struct S { int i; } a; {}`) are among them, before the
/// function, and so are those declared in the parameters of a type, `struct S` of `typedef void
/// F(struct S *);`, `void (*p)(struct S *);` or `void f(void (*)(struct S *));`. Of those declared
/// in the parameters of a declared function itself only a structure or union without a name,
/// `void f(struct { int i; } *);`, has a line, `struct S` of `void f(struct S *);` has none. What
/// is declared in the braces of a tag is among the children of its definition alone. A declaration
/// in a block is a child of its `DeclStmt`. All have these keys, in this order:
///
/// - `name`, if it has one;
/// - `file`, at depth 0: the file it is in, as `#line` has it;
/// - `type` and `desugared`, but for a `StaticAssertDecl`: of a `TypedefDecl` those of the type it
///   names; of a tag `type` alone, if it has no name: that spelling has its place, by which the
///   types name it;
/// - `storage`: `extern`, `static`, `auto` or `register`, if it is written;
/// - `tls=1` with `_Thread_local`, `inline=1` with `inline`, `noreturn=1` for a function with
///   `_Noreturn`, and for each later declaration of one, without it too (the attribute `noreturn`
///   is in the type);
/// - `decl`, but for a `StaticAssertDecl`;
/// - `previous=1` if there is an earlier declaration of the entity.
///
/// The kinds, with the keys and the children each has besides:
///
/// - `VarDecl`: its initializer or `null`;
/// - `FunctionDecl`: a `ParmVarDecl` for each parameter, then the body or `null`;
/// - `ParmVarDecl`: no child; the type is the adjusted one;
/// - `TypedefDecl`: the bounds of its type (see below);
/// - `RecordDecl`: `tag=struct` or `tag=union`; the declaration that defines it has `complete=1`
///   and as children what is declared in it: `FieldDecl`s, `RecordDecl`s, `EnumDecl`s and
///   `StaticAssertDecl`s;
/// - `EnumDecl`: `underlying`, the type written after its name (`enum E : short`), without
///   qualifiers, on each declaration; `complete=1` and the `EnumConstantDecl`s, likewise. A tag
///   declared in the value of an enumerator, `struct T` of `enum { X = sizeof(struct T { int m; })
///   }`, is a child of the `EnumDecl` in Clang; here it is a line of depth 0 after it, inside a
///   body no line at all;
/// - `FieldDecl`: `width`, of a bit-field; no child;
/// - `EnumConstantDecl`: `value`; no child, not even the expression of the value;
/// - `StaticAssertDecl`: its condition; its message is not in the tree.
///
/// The attributes written on a declaration are children too, after the others, but before the
/// members or enumerators of a tag. Their order means nothing: `packed`, `overloadable` and `asm`
/// come last wherever they are written, those of a tag are in an order of their own. KIND is
/// `Attr`, there is no child, and the keys are
///
/// - `name`: as in attrs.def (`packed`, not `__packed__`), or `_Alignas`, or `asm` for the asm
///   label;
/// - `value`, of `aligned` and `_Alignas`: the alignment, that of the target for `aligned` alone;
/// - `argument`: the first argument, if attrs.def has it as a string literal (that of `section`,
///   `alias` or `deprecated`, not that of `visibility`); the label of `asm`;
/// - `function` and `decl`, of `cleanup`: the name and the number of its function; of several the
///   first one is called.
///
/// Those of a tag are what its definition has in the end, each once, with `value` for `aligned`;
/// only its definition shows them. But `deprecated` and `unavailable` are those written on the
/// declaration, whether it is the definition or not, as for any other one. `transparent_union` is
/// one of a union's, also if a typedef of the union has it. Those an earlier declaration has are
/// not repeated on a later one. `_Noreturn` is the key above, `noreturn` a part of the type. An
/// attribute subc drops from a parameter, a member or a typedef name is not there.
///
/// ## Bounds
///
/// The expressions of the bounds of arrays of variable length, which are in no node, are children
/// of two kinds. Of a `TypedefDecl` they are those of Tree_nextBound(), from the outermost one: `n`
/// and `m` of `int[n][m]`; Clang has the nodes of the type there, and among them the expression of
/// the inner dimension first, `m` and `n`. Of a `UnaryExprOrTypeTraitExpr` of a type they are those
/// of its outermost dimensions, from the outermost one in Clang too, as long as the type is an
/// array written there: `n` and `m` of `int[n][m]`, `3` and `n` of `int[3][n]`, none of
/// `int (*)[n]`, of a typedef name or of `typeof(int[n])`. A bound is a value: the `n` is an
/// `ImplicitCastExpr` over the `DeclRefExpr`. Those in the parameters of a function type are not
/// shown, of `typedef void F(int n, int (*a)[n])` none; Clang has that one in the type.
///
/// ## Statements
///
/// An expression statement is the line of its expression. The others have their parts as children,
/// `null` for one that is left out:
///
/// - `NullStmt`, `BreakStmt`, `ContinueStmt`: none;
/// - `CompoundStmt`: the statements; `DeclStmt`: the declarations;
/// - `IfStmt`: the condition, the statement, that after `else`;
/// - `SwitchStmt`, `WhileStmt`: the condition, the body; `DoStmt`: the body, the condition;
/// - `ForStmt`: the first clause, the condition, the third clause, the body (Clang has one more,
///   the second, for the declaration in the condition that C++ has);
/// - `CaseStmt`: the constant, the last one of a GNU range, the statement; key `constant`: the
///   value of the first; `DefaultStmt`: the statement;
/// - `LabelStmt`: an `Attr` for each attribute of the label, then the statement; `GotoStmt`: none;
///   both with the keys `label`, a number, and `name`;
/// - `ReturnStmt`: the value;
/// - `AttributedStmt`: an `Attr` for each attribute (key `name` alone), then the statement.
///
/// ## Expressions
///
/// Every expression but an `UnresolvedLookupExpr` has `type`, `desugared` and `category`, `lvalue`
/// or `prvalue`; a function designator is a `prvalue`. Then come, by kind:
///
/// - `IntegerLiteral`: `value`; `CharacterLiteral`: `value`, with its sign (`'\xff'` is -1, where
///   Clang writes 4294967295), and `prefix` (`L`, `u` or `U`), if it has one;
/// - `FloatingLiteral`: `bits`, the encoding in the format of the type, in hexadecimal with all its
///   digits (4, 8, 16, 20 or 32); `unknown` if this host cannot compute it;
/// - `StringLiteral`: `units`, the code units in hexadecimal, two digits at least, separated by
///   spaces, without the NUL that ends it; `prefix` (`u8`, `L`, `u` or `U`), if it has one;
/// - `DeclRefExpr`: `decl`, `declkind` (the KIND of a declaration), `name`, `decltype` (the type of
///   the declaration); an enumeration constant is one too;
/// - `ParenExpr`: the expression;
/// - `UnaryOperator`: `op`, `postfix=1`; the operand;
/// - `BinaryOperator`: `op`, `=` and `,` among them; the operands;
/// - `CompoundAssignOperator`: `op`, `compute`: the type the operation is done in, where Clang has
///   two (`computeLHSType`, `computeResultType`); the operands;
/// - `ConditionalOperator`: the three operands;
/// - `BinaryConditionalOperator`, GNU `a ?: b`: the condition, which is `a` itself; the second
///   operand as it is converted, the conversions, if any, over an `OpaqueValueExpr`; `b`. The
///   `OpaqueValueExpr`, the value of `a`, has no child and no more keys. Clang has one more child,
///   the second: the `OpaqueValueExpr` as the condition;
/// - `ImplicitCastExpr`, `CStyleCastExpr`: `cast`, Clang's name of the conversion; the operand;
/// - `UnaryExprOrTypeTraitExpr`: `name`: `sizeof`, `alignof` for `_Alignof`, `__alignof`;
///   `argtype`: the type, if one is written, whose bounds (see above) are the children; else the
///   operand;
/// - `ArraySubscriptExpr`: the operands as written; `MemberExpr`: `name` (empty for an anonymous
///   member), `arrow=1`, `index`: that of the member in its record, `decl`: its number; what it is
///   a member of;
/// - `CallExpr`: the function, the arguments: also a call of an atomic builtin, Clang's
///   `AtomicExpr`;
/// - `GenericSelectionExpr`: `controltype` if a type is written in the place of the controlling
///   expression, whose child is then `null`; the controlling expression, then for each association
///   a line `Association` with `type` and `desugared` (neither for `default`) and `selected=1`,
///   with the expression as child;
/// - `ChooseExpr` (`__builtin_choose_expr`): `chosen`, 1 or 2; the three operands;
/// - `OffsetOfExpr`: `of`: what is between the parentheses, `struct S, a[i].b`; the indexes are the
///   children;
/// - `TypeTraitExpr` (`__builtin_types_compatible_p`): `types`: what is between the parentheses;
/// - `VAArgExpr`: the list; `PredefinedExpr`: `name`, and the `StringLiteral`;
/// - `CompoundLiteralExpr`: the initializer. An argument that initializes a transparent union is,
///   as in Clang, a `CompoundLiteralExpr` with an `InitListExpr`, here a `prvalue`;
/// - `UnresolvedLookupExpr`: a set of overloaded functions of which none was chosen, the operand of
///   a `__builtin_choose_expr` that is not, or an argument of a `__sync_*` builtin after those it
///   takes: `name`. The parentheses, the `&` and the `__extension__` around it have the type
///   `<overloaded function type>`, and are an `lvalue` but for `&`;
/// - `RecoveryExpr`: never, as there is no text after an error.
///
/// ## Initializers
///
/// An initializer that is an expression, or the string literal of an array, is the line of the
/// expression; to the outermost line of such a string literal (it may be in parentheses, after
/// `__extension__`, or selected by `_Generic` or `__builtin_choose_expr`) belongs `init`, the type
/// of the array it initializes, that of the literal being its own. Braces around it are not in the
/// tree: for `char m[] = {"hi"}`, and for a compound literal, Clang has an `InitListExpr` over it
/// (not for one in a list). The other nodes have `type`, `desugared` and `category=prvalue`:
///
/// - `InitListExpr`. Of an array its children are its entries, each with `first` and `last`, the
///   elements it is for, which cover all elements once and in order: elements after each other that
///   have one node (those of a GNU range) are one entry, and so are those that are initialized to
///   zero because nothing is written for them. Of a complex type they are likewise its two
///   parts, if two are written; of one value there is that alone, without the keys, of `{}`
///   nothing. Of a structure there is a child for each member that has a name or is anonymous, and
///   of a scalar one, or none for `{}`. Of a union there are the keys `field`, the name of the
///   member that is initialized (empty for an anonymous one), and `decl`, its number, and its
///   initializer; for `{}` it is the first member and has none, and a union without members has
///   neither key. With `overridden=1` the list was the updater of a `DesignatedInitUpdateExpr`
///   until it initialized another member of a union: Clang still has that node;
/// - `ImplicitValueInitExpr`: zero, for what nothing is written for; no child;
/// - `NoInitExpr`: the same in the updater of a `DesignatedInitUpdateExpr`: what the base gives it;
/// - `DesignatedInitUpdateExpr`: a value and what later designators changed of it: the base, then
///   the `InitListExpr` of the changes. With `elided=1` the changes began with an item without
///   braces; Clang has only their list then;
/// - `AtomicInitExpr`: subc's own, for an atomic object initialized by a list or an update, which
///   is its child: Clang rejects it, or has the list alone.
///
/// A node that several places have is written in each: the text of ranges in ranges grows with the
/// number of the places, as Clang's does.

#include "Sema.h"
#include "StringBuffer.h"
#include "UintptrVoidTable.h"

/// The texts of the bodies of a translation unit, which are gone when the declarations are written
/// (see Parser_setBodyObserver()), and what the lines of all its trees share. All fields are
/// private.
typedef struct TreeDump {
  /// The state the trees were made with.
  Sema *s_;
  /// The lines of the bodies, one body after the other, each ended by a NUL.
  StringBuffer bodies_;
  /// Where the lines of the body of each function (Decl *) start in \c bodies_.
  UintptrVoidTable starts_;
  /// The number of each entity met so far, by its first declaration (Decl *) or, of a member of a
  /// built-in record, by its RecordMember *, from 1.
  UintptrVoidTable numbers_;
} TreeDump;

/// Start with no body.
///
/// \param d The dump to initialize (must not be NULL).
/// \param s The state (must not be NULL); it must outlive \p d.
void TreeDump_init(TreeDump *d, Sema *s);

/// Free the texts.
///
/// \param d The dump (must not be NULL).
void TreeDump_done(TreeDump *d);

/// Write the lines of a function's body and keep them for TreeDump_print(): a ParserBodyObserver.
/// Nothing after an error. Trees of any depth take no more of the machine stack.
///
/// \param context The TreeDump (must not be NULL).
/// \param fn The function, with its body (must not be NULL).
void TreeDump_addBody(void *context, const Decl *fn);

/// Append the whole text to \p out, at the end of the translation unit; nothing after an error.
///
/// \param d The dump, told of every body (must not be NULL).
/// \param out Receives the text (initialized, must not be NULL).
void TreeDump_print(TreeDump *d, StringBuffer *out);

#endif // TREEDUMP_H
