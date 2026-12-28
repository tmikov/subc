#ifndef DECLDUMPINTERNAL_H
#define DECLDUMPINTERNAL_H

/// \file DeclDumpInternal.h
/// What the files of the dump of a translation unit share: DeclDump.c (the declarations),
/// InitDump.c (their initializers) and StmtDump.c (the bodies of functions). Not part of the
/// interface of the dump, DeclDump.h.

#include "DeclDump.h"

#include "GrowableBuffer.h"
#include "Init.h"
#include "UintptrVoidTable.h"

/// The state of a dump.
typedef struct Dump {
  /// The compilation.
  Sema *s_;
  /// The text.
  StringBuffer *out_;
  /// The bodies of the functions, or NULL.
  BodyDump *bodies_;
  /// The nodes of initializers written already that a later line may refer to, each with its
  /// number.
  UintptrVoidTable numbers_;
  /// The number of nodes numbered.
  size_t numberCount_;
  /// The numbered list written last of each type, by a key of InitDump.c's.
  UintptrVoidTable previous_;
  /// The numbered list written last that holds each subobject at its place, by such a key too.
  UintptrVoidTable holders_;
  /// The declarations whose contents the lines of another show: the constants of the
  /// enumerations and the definitions of the types of anonymous members.
  UintptrVoidTable shownElsewhere_;
  /// The stack of the walk of an initializer (entries of InitDump.c's), the next line on top.
  GrowableBuffer lines_;
  /// The subobjects of the list being walked (such entries too), in layout order.
  GrowableBuffer children_;
} Dump;

/// Start a dump.
///
/// \param d The dump to initialize.
/// \param s The compilation.
/// \param bodies The bodies of the functions, or NULL.
/// \param out Receives the text; not freed with the dump.
void Dump_init(Dump *d, Sema *s, BodyDump *bodies, StringBuffer *out);

/// Free what the dump holds.
///
/// \param d The dump.
void Dump_done(Dump *d);

/// Append the line of a declaration and the lines under it.
///
/// \param d The dump.
/// \param decl The declaration.
/// \param depth The levels of indentation of its line.
void Dump_appendDecl(Dump *d, const Decl *decl, unsigned depth);

/// Start a line.
///
/// \param d The dump.
/// \param depth The levels of indentation.
void Dump_indent(Dump *d, unsigned depth);

/// Append a space and a type, quoted.
///
/// \param d The dump.
/// \param t The type.
void Dump_appendType(Dump *d, QualType t);

/// Append the line and the column of a place, as Clang counts them in a diagnostic: ` L:C`.
///
/// \param sm The sources.
/// \param loc The place.
/// \param out Receives the text.
void Dump_appendPlace(const SourceMgr *sm, SMLoc loc, StringBuffer *out);

/// Append the lines of an initializer.
///
/// \param d The dump.
/// \param init The tree.
/// \param depth The levels of indentation of its first line.
void Dump_appendInit(Dump *d, const Init *init, unsigned depth);

#endif // DECLDUMPINTERNAL_H
