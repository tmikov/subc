#ifndef BODYREADER_H
#define BODYREADER_H

/// \file BodyReader.h
/// The bodies of functions as the unit tests read them: each body once, while its statements are
/// there.

#include "ParserFixture.h"
#include "Stmt.h"

#include <stdbool.h>
#include <stddef.h>

/// The reader of the bodies of a source: the observer of a parse.
typedef struct BodyReader {
  /// Called with the body of each function, or NULL.
  void (*read)(struct BodyReader *r, Stmt *body);
  /// The state of sema.
  Sema *sema;
  /// The number of functions whose body was read.
  size_t bodies;
  /// The number of statements read, of all of them.
  size_t statements;
  /// The deepest nesting.
  size_t depth;
  /// What the reader writes.
  StringBuffer text;
} BodyReader;

/// The ParserBodyObserver of a reader, for a parser that BodyReader_parse() does not start.
///
/// \param context The BodyReader.
/// \param fn The function, with its body.
void BodyReader_observe(void *context, const Decl *fn);

/// Parse a source for x86-64 Linux with the bodies of its functions.
///
/// \param f The fixture to initialize; the caller frees it.
/// \param src The source.
/// \param r The reader to initialize; the caller frees its text.
/// \param read Called with each body, or NULL.
void BodyReader_parse(
    ParserFixture *f,
    const char *src,
    BodyReader *r,
    void (*read)(BodyReader *r, Stmt *body));

/// Fail unless nothing of a body is left open after a parse.
///
/// \param f The fixture.
void BodyReader_expectClosed(ParserFixture *f);

/// A BodyReader::read: count the statements and measure how deep they are in each other, and
/// write their dump.
///
/// \param r The reader.
/// \param body The body.
void BodyReader_countAndDump(BodyReader *r, Stmt *body);

/// A BodyReader::read: write the shape of the body, its statements without their expressions:
/// `while(X)`, `if(X, Y)`, `switch(X)`, `case(X)`, `L(X)` for a label `L`, `{X Y}` for a block,
/// `;`, and `e` for an expression. Recursive: for small trees.
///
/// \param r The reader.
/// \param body The body.
void BodyReader_describe(BodyReader *r, Stmt *body);

#endif // BODYREADER_H
