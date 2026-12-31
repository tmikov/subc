#ifndef SEMATAGINTERNAL_H
#define SEMATAGINTERNAL_H

/// \file SemaTagInternal.h
/// What the parts of sema that take structures, unions and enumerations share (SemaTag.c,
/// SemaField.c, SemaEnum.c): the frame of a definition being parsed; and what the files of the
/// other declarations share (SemaDecl.c, SemaRedecl.c). Not part of sema's interface; named
/// `Sema_*` as it is (see Sema.h).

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
  /// For an enumeration, where what the values of its constants use starts in Sema::uses_.
  size_t usesStart;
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

/// Append a tag as Clang quotes its declaration in a diagnostic: `'E'`, also for one without a name
/// that the typedef `E` names, or for an anonymous one `'enum (unnamed at t.c:1:8)'`.
///
/// \param s The state.
/// \param tag The declaration that defines it.
/// \param isAnonymousMember Whether it is that of an anonymous member: `(anonymous at t.c:1:8)`.
/// \param out Receives the text.
void Sema_appendTagName(Sema *s, const Decl *tag, bool isAnonymousMember, StringBuffer *out);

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

#endif // SEMATAGINTERNAL_H
