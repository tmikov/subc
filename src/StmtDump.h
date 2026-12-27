#ifndef STMTDUMP_H
#define STMTDUMP_H

/// \file StmtDump.h
/// StmtDump - the text dump of the bodies of functions, a part of that of the declarations
/// (DeclDump.h, where the format is).
///
/// A body is gone by the time the declarations are dumped, at the end of the translation unit
/// (see Parser_setBodyObserver()): BodyDump writes the text of each one while it is there.

#include "Sema.h"
#include "Stmt.h"
#include "StringBuffer.h"
#include "UintptrVoidTable.h"

/// Append the lines of a statement and of those in it. Statements nested to any depth take no more
/// of the machine stack.
///
/// \param s The state the statement was made with (must not be NULL).
/// \param stmt The statement (must not be NULL).
/// \param depth The levels of indentation of its first line.
/// \param out Receives the text (initialized, must not be NULL).
void StmtDump_print(Sema *s, Stmt *stmt, unsigned depth, StringBuffer *out);

/// The texts of the bodies of a translation unit. All fields are private.
typedef struct BodyDump {
  /// The state the bodies were made with.
  Sema *s_;
  /// The texts, one after the other, each ended by a NUL.
  StringBuffer text_;
  /// Where the text of each function (Decl *) starts in \c text_.
  UintptrVoidTable starts_;
} BodyDump;

/// Start with no body.
///
/// \param b The texts to initialize (must not be NULL).
/// \param s The state (must not be NULL); it must outlive \p b.
void BodyDump_init(BodyDump *b, Sema *s);

/// Free the texts.
///
/// \param b The texts (must not be NULL).
void BodyDump_done(BodyDump *b);

/// Write the text of a function's body: a ParserBodyObserver.
///
/// \param context The BodyDump (must not be NULL).
/// \param fn The function, with its body (must not be NULL).
void BodyDump_add(void *context, const Decl *fn);

/// \param b The texts (must not be NULL).
/// \param fn A function (must not be NULL).
/// \return the lines of its body, indented by one level, valid until the next one is written; NULL
///   if none was.
const char *BodyDump_find(BodyDump *b, const Decl *fn);

#endif // STMTDUMP_H
