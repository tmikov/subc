#ifndef BODYREADER_H
#define BODYREADER_H

/// \file BodyReader.h
/// The bodies of functions as the unit tests read them: each body once, while its statements are
/// there.

#include "ParserFixture.h"
#include "Stmt.h"

#include <float.h>
#include <stdbool.h>
#include <stddef.h>

/// A target whose `long double` this host has no type of, whatever host it is: subc knows no value
/// of it.
#if LDBL_MANT_DIG == 113
#define UNKNOWN_LONG_DOUBLE_TARGET "x86_64-linux-gnu"
#else
#define UNKNOWN_LONG_DOUBLE_TARGET "aarch64-linux-gnu"
#endif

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

/// Parse a source and read the bodies of its functions.
///
/// \param f The fixture to initialize; the caller frees it.
/// \param target The name of the target.
/// \param src The source.
/// \param r The reader to initialize; the caller frees its text.
/// \param read Called with each body, or NULL.
void BodyReader_parseFor(
    ParserFixture *f,
    const char *target,
    const char *src,
    BodyReader *r,
    void (*read)(BodyReader *r, Stmt *body));

/// Parse a source for x86-64 Linux and read the bodies of its functions.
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
