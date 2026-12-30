#ifndef TREEDUMPINTERNAL_H
#define TREEDUMPINTERNAL_H

/// \file TreeDumpInternal.h What the files of the dump of the trees share: TreeDump.c (the walk,
/// the statements and the initializers), TreeDumpDecl.c (the declarations) and TreeDumpExpr.c (the
/// expressions). Not part of the interface of the dump, TreeDump.h, which has the format.

#include "TreeDump.h"

#include "Decl.h"
#include "Expr.h"

#include <stdbool.h>
#include <stdint.h>

/// What writes a part of the text: the body of a function, or the declarations.
typedef struct TreeWriter {
  /// The dump.
  TreeDump *d;
  /// Receives the lines.
  StringBuffer *out;
  /// Keys for the next line of the walk, those of its place in an initializer.
  StringBuffer placeKeys;
  /// The declarations that are children of a tag (Decl *), which have no line of depth 0.
  UintptrVoidTable inTags;
  /// The width of each bit-field (Decl *) of the tags met so far, plus 1.
  UintptrVoidTable widths;
} TreeWriter;

// ---------------------------------------------------------------------------------------------
// Lines, keys and values (TreeDump.c)

/// Start a line. A newline ends it, but that of a node of the walk TreeWriter_endNode().
///
/// \param w The writer.
/// \param depth Its depth.
/// \param kind The name of the node.
void TreeWriter_startLine(TreeWriter *w, unsigned depth, const char *kind);

/// End the line of a node of the walk, with the keys of its place.
///
/// \param w The writer.
void TreeWriter_endNode(TreeWriter *w);

/// Append a value, its bytes escaped.
///
/// \param out Receives it.
/// \param data The bytes.
/// \param length Their number.
void TreeDump_appendEscaped(StringBuffer *out, const char *data, size_t length);

/// Append a key and its value.
///
/// \param out Receives them.
/// \param name The key.
/// \param value The value, not escaped yet.
void TreeDump_key(StringBuffer *out, const char *name, const char *value);

/// Append a key and a number.
///
/// \param out Receives them.
/// \param name The key.
/// \param value The number.
void TreeDump_keyNumber(StringBuffer *out, const char *name, uint64_t value);

/// Append a key that says yes, if it is so.
///
/// \param out Receives it.
/// \param name The key.
/// \param holds Whether it is so.
void TreeDump_keyFlag(StringBuffer *out, const char *name, bool holds);

/// Append a key and an integer of a type of C.
///
/// \param w The writer.
/// \param name The key.
/// \param type The type, which says whether the integer is signed.
/// \param value The integer.
void TreeWriter_keyInteger(TreeWriter *w, const char *name, QualType type, Int128 value);

/// Append a key and the spelling of a type as written.
///
/// \param out Receives them.
/// \param name The key.
/// \param type The type.
void TreeDump_keyType(StringBuffer *out, const char *name, QualType type);

/// Append the keys `type` and `desugared` of a type.
///
/// \param w The writer.
/// \param type The type.
void TreeWriter_typeKeys(TreeWriter *w, QualType type);

/// Append a key and the number of the entity a declaration declares.
///
/// \param w The writer.
/// \param name The key.
/// \param decl The declaration.
void TreeWriter_keyEntity(TreeWriter *w, const char *name, const Decl *decl);

/// Append the key `decl` and the number of a member of a structure or union, that of its
/// declaration; one of a built-in record, which has none, has a number too.
///
/// \param w The writer.
/// \param member The member.
void TreeWriter_keyMember(TreeWriter *w, const RecordMember *member);

/// Append a key and the name of a declaration, if it has one.
///
/// \param w The writer.
/// \param decl The declaration.
void TreeWriter_keyName(TreeWriter *w, const Decl *decl);

// ---------------------------------------------------------------------------------------------
// Declarations (TreeDumpDecl.c)

/// Write the line of an attribute of which nothing but its name is shown.
///
/// \param w The writer.
/// \param depth Its depth.
/// \param name Its name.
void TreeWriter_attrNamed(TreeWriter *w, unsigned depth, const char *name);

/// Write the lines of the attributes written on a declaration that is no tag.
///
/// \param w The writer.
/// \param depth Their depth.
/// \param decl The declaration.
void TreeWriter_attrs(TreeWriter *w, unsigned depth, const Decl *decl);

/// \param decl A declaration.
/// \return Clang's name of its kind.
const char *TreeDump_declKind(const Decl *decl);

/// \param decl A declaration.
/// \return whether it defines a structure, a union or an enumeration.
bool TreeDump_isTagDefinition(const Decl *decl);

/// Write the line of a declaration, and for a tag those of its attributes.
///
/// \param w The writer.
/// \param decl The declaration.
/// \param depth Its depth.
void TreeWriter_decl(TreeWriter *w, const Decl *decl, unsigned depth);

// ---------------------------------------------------------------------------------------------
// Expressions (TreeDumpExpr.c)

/// Write the line of an expression; for the argument that initializes a transparent union also that
/// of the initializer list Clang has in the compound literal.
///
/// \param w The writer.
/// \param e The expression.
/// \param depth Its depth.
void TreeWriter_expr(TreeWriter *w, const Expr *e, unsigned depth);

/// Write the line `Association` of an association of a `_Generic`.
///
/// \param w The writer.
/// \param e The `_Generic`.
/// \param i The index of the association.
/// \param depth Its depth.
void TreeWriter_association(TreeWriter *w, const Expr *e, unsigned i, unsigned depth);

#endif // TREEDUMPINTERNAL_H
