#ifndef SEMATAGINTERNAL_H
#define SEMATAGINTERNAL_H

/// \file SemaTagInternal.h
/// What the parts of sema that take structures, unions and enumerations share (SemaTag.c,
/// SemaField.c, SemaEnum.c, SemaAttrTag.c): the frame of a definition being parsed, and what they
/// need of the other declarations (SemaDecl.c, SemaFunction.c, SemaRedecl.c, SemaAttr.c). Not part
/// of sema's interface; named `Sema_*` as it is (see Sema.h).

#include "SemaTag.h"

/// A structure, union or enumeration being defined.
typedef struct TagFrame {
  /// Its tag.
  Decl *tag;
  /// Its type, unqualified.
  QualType type;
  /// Where its keyword is.
  SMLoc kwLoc;
  /// The index of its first member in SemaTags::members_, or of its first constant in
  /// SemaTags::enumConsts_.
  size_t memberStart;
  /// The index of its first name in SemaTags::names_.
  size_t nameStart;
  /// For a structure or union, the index of its first child in SemaTags::children_.
  size_t childStart;
  /// The number of the names of its anonymous members' members that it took.
  unsigned injectedNames;
  /// The `#pragma pack` value at its opening brace.
  unsigned packAtOpen;
  /// What the attributes after its keyword give.
  DeclAttrs keywordAttrs;
  /// Whether an error made it invalid.
  bool invalid;
  /// For an enumeration: the last constant declared, NULL before the first and after one that
  /// was dropped (the next one starts again from 0, as in Clang).
  Decl *lastConst;
  /// For an enumeration complete at its head, the integer type it has there: its fixed underlying
  /// type, or the type `mode` after `enum` gives it; a NULL type for any other.
  QualType headType;
  /// Whether an enumeration was completed at its head by `mode` (it has no fixed type).
  bool modeAtHead;
  /// For a structure or union, the first `transparent_union` after its keyword, checked again at
  /// its closing brace (see Sema_recheckTransparentUnion()); NULL for none.
  const Attr *keywordTransparent;
} TagFrame;

/// A name among the members of the records being defined.
typedef struct MemberName {
  /// The name.
  Ident *id;
  /// The member that has it: a member of the record, or of one of its anonymous members.
  Decl *decl;
  /// The value of SemaTags::index_ for \c id before this entry (0 for none).
  uintptr_t prev;
} MemberName;

/// \param s The state, with a definition being parsed.
/// \return the frame of the innermost definition being parsed.
TagFrame *Sema_tagFrame(Sema *s);

/// Start a definition.
///
/// \param s The state.
/// \param frame Its frame, copied.
void Sema_pushTagFrame(Sema *s, const TagFrame *frame);

/// End the innermost definition.
///
/// \param s The state, with a definition being parsed.
void Sema_popTagFrame(Sema *s);

/// Give the declaration that defines a tag its children (Decl::u.tag.children), copied to the
/// compilation's arena.
///
/// \param s The state.
/// \param tag The declaration.
/// \param children Its children, in order.
/// \param count Their number.
void Sema_setTagChildren(Sema *s, Decl *tag, Decl *const *children, size_t count);

/// Record whether the name of a function made visible at file scope is an overload set there
/// (Decl::overloadSet), from its own `overloadable` (but for an entity whose first declaration is
/// invalid) and the functions it hides.
///
/// \param d The function.
void Sema_updateOverloadSet(Decl *d);

/// Make a definition invalid after it was declared (an incomplete result type), so that the
/// state of its entity (see DeclDefs) and of its name (Decl::overloadSet) no longer counts it as
/// valid.
///
/// \param d The definition, of an object or a function.
void Sema_invalidateDefinition(Decl *d);

/// The specifiers of a declaration of a tag alone that apply to nothing (Clang's
/// ParsedFreeStandingDeclSpec(), SemaDecl.c): `'static' ignored on this declaration` for each
/// storage class, `_Thread_local`, `const` and `volatile`, and for a tag `attribute 'x' is ignored,
/// place it after "struct" to apply attribute to type declaration` for each attribute.
///
/// \param s The state.
/// \param ds The specifiers.
void Sema_warnTagDeclSpecifiers(Sema *s, const DeclSpec *ds);

/// The checks of Clang's CheckMain() in C, in its order: on the specifiers, `static` (a warning),
/// `inline` (an error), `_Noreturn` (an extension warning on by default, with a note); a return
/// type other than `int` (`'main' must return 'int'` where the type specifiers start); for a
/// prototype, `...` (the extension `'main' is not allowed to be declared variadic`), more than 3
/// parameters (4 on the macOS targets: `too many parameters (N) for 'main': must be 0, 2, or 3`),
/// each of the first 3 (or 4) of another type than `int`, `char **`, `char **`, `char **` (`first
/// parameter of 'main' (argument count) must be of type 'int'`, ...), and one parameter alone
/// (the warning `only one parameter on 'main' declaration`, unless an error came before), all at
/// the name. Each error makes the declaration invalid.
///
/// \param s The state.
/// \param ds The specifiers.
/// \param d The declarator.
/// \param type The type of the function.
/// \return false after an error.
bool Sema_checkMain(Sema *s, const DeclSpec *ds, const Declarator *d, QualType type);

/// Check the parameters of a function definition as Clang's CheckParmsForFunctionDef() does,
/// each in turn: a valid one of incomplete type is `variable has incomplete type 'T'` with the
/// note of Sema_noteIncompleteType(), and becomes invalid (C11 6.9.1p7); one without a name is
/// the C23 extension `omitting the parameter name in a function definition is a C23 extension`
/// (C11 6.9.1p5); one whose type has a `[*]` bound the error `variable length array must be bound
/// in function definition`; all where its name is or would be.
///
/// \param s The state.
/// \param fn The function derivation of the definition's declarator.
void Sema_checkDefinitionParams(Sema *s, const DeclChunk *fn);

/// Report `'x' attribute takes no arguments` if \p a has any.
///
/// \param s The state.
/// \param a The attribute.
/// \return whether it has none.
bool Sema_checkNoAttrArguments(Sema *s, const Attr *a);

/// Report an attribute without effect where it is written: \p format at it, with its name for
/// the first `%s`.
///
/// \param s The state.
/// \param a The attribute.
/// \param format The text.
void Sema_warnIgnoredAttr(Sema *s, const Attr *a, const char *format);

/// Act on one attribute of a declaration (see Sema_processDeclAttrs()).
///
/// \param s The state.
/// \param kind The kind of the declaration.
/// \param ds Its specifiers.
/// \param isInline Whether `inline` is written on it.
/// \param a The attribute.
/// \param type The type of the declaration, replaced by `mode`.
/// \param out What the attributes give.
/// \param value Receives the alignment of `aligned`, 0 after an error.
/// \return whether Clang keeps the attribute on the declaration (see DeclExtra::attrs).
bool Sema_actOnAttr(
    Sema *s,
    DeclKind kind,
    const DeclSpec *ds,
    bool isInline,
    const Attr *a,
    QualType *type,
    DeclAttrs *out,
    unsigned *value);

/// `transparent_union` on a typedef of a union, as Clang's handleTransparentUnionAttr() takes
/// it: on a union not defined, `transparent_union attribute can only be applied to a union
/// definition; attribute ignored`; else the union is checked (see Sema_checkTransparentUnion())
/// and becomes transparent.
///
/// \param s The state.
/// \param a The attribute.
/// \param type The union type.
/// \return whether the union is transparent.
bool Sema_typedefTransparentUnion(Sema *s, const Attr *a, QualType type);

#endif // SEMATAGINTERNAL_H
