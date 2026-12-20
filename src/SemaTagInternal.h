#ifndef SEMATAGINTERNAL_H
#define SEMATAGINTERNAL_H

/// \file SemaTagInternal.h
/// What the parts of sema that take structures, unions and enumerations share (SemaTag.c,
/// SemaEnum.c): the frame of a definition being parsed. Not part of sema's interface.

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
} TagFrame;

/// \param s The state, with a definition being parsed.
/// \return the frame of the innermost definition being parsed.
TagFrame *SemaTags_top(Sema *s);

/// Start a definition.
///
/// \param s The state.
/// \param frame Its frame, copied.
void SemaTags_push(Sema *s, const TagFrame *frame);

/// End the innermost definition.
///
/// \param s The state, with a definition being parsed.
void SemaTags_pop(Sema *s);

/// The specifiers of a declaration of a tag alone that apply to nothing (Clang's
/// ParsedFreeStandingDeclSpec(), SemaDecl.c): `'static' ignored on this declaration` for each
/// storage class, `_Thread_local`, `const` and `volatile`, and for a tag `attribute 'x' is ignored,
/// place it after "struct" to apply attribute to type declaration` for each attribute.
///
/// \param s The state.
/// \param ds The specifiers.
void Sema_warnTagDeclSpecifiers(Sema *s, const DeclSpec *ds);

#endif // SEMATAGINTERNAL_H
