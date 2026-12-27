#ifndef DECLDUMPINTERNAL_H
#define DECLDUMPINTERNAL_H

/// \file DeclDumpInternal.h
/// What the files of the dump of a translation unit share: DeclDump.c (the declarations) and
/// InitDump.c (their initializers). Not part of the interface of the dump, DeclDump.h.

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
  /// The numbered nodes written already (see isNumbered()), each with its number.
  UintptrVoidTable numbers_;
  /// The number of nodes numbered.
  size_t numberCount_;
  /// The numbered list referToLists() looked at last, for each previousKey().
  UintptrVoidTable previous_;
  /// The latest numbered list referToLists() looked at with each subobject, under its
  /// holderKey().
  UintptrVoidTable holders_;
  /// The declarations whose contents the lines of another show (see noteShownElsewhere()): the
  /// constants of the enumerations and the definitions of the types of anonymous members.
  UintptrVoidTable shownElsewhere_;
  /// The stack of the walk of an initializer (InitLine), the next line on top.
  GrowableBuffer lines_;
  /// The subobjects of the list being walked (InitLine), in layout order.
  GrowableBuffer children_;
} Dump;

/// The prefix of the line of a subobject.
typedef enum Label {
  /// None: the initializer of an object, the base and the changes of an update, the expression
  /// of a braced scalar.
  LABEL_NONE,
  /// `[first]` or `[first...last]`.
  LABEL_ELEMENT,
  /// `.name` or `.name...lastName`.
  LABEL_MEMBER,
} Label;

/// What an entry of the stack of the walk of an initializer is.
typedef enum LineKind {
  /// The line of a node, or of a hole.
  LINE_NODE,
  /// The line of subobjects that hold what those of a numbered list do.
  LINE_AS,
  /// The lines under a list, an update or an INIT_ATOMIC, to be collected once what precedes them
  /// is written.
  LINE_BODY,
} LineKind;

/// An entry of the stack of the walk of an initializer.
typedef struct InitLine {
  /// What it is.
  LineKind kind;
  /// The node; NULL for a hole.
  const Init *init;
  /// The levels of indentation.
  unsigned depth;
  /// The prefix.
  Label label;
  /// LABEL_ELEMENT and LABEL_MEMBER: the first and the last element or member.
  uint64_t first, last;
  /// LABEL_MEMBER: the first and the last member, NULL for an anonymous one.
  const UniqString *name, *lastName;
  /// The list whose subobject it is, or NULL; for a list under an INIT_ATOMIC, that of the atomic
  /// subobject.
  const Init *list;
  /// LINE_AS: the number of the list referred to.
  size_t number;
} InitLine;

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

/// Append the lines of an initializer.
///
/// \param d The dump.
/// \param init The tree.
/// \param depth The levels of indentation of its first line.
void Dump_appendInit(Dump *d, const Init *init, unsigned depth);

#endif // DECLDUMPINTERNAL_H
