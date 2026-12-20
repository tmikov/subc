#ifndef STREAMFIXTURE_H
#define STREAMFIXTURE_H

/// \file StreamFixture.h
/// A token stream over a preprocessor fixture, for the unit tests of the token stream.

#include "TokenStream.h"

#include "PPFixture.h"

#include <stdbool.h>

/// A token stream over a preprocessor fixture.
typedef struct StreamFixture {
  /// The preprocessor, started on "test.c".
  PPFixture pp;
  /// The identifier table over the preprocessor's identifiers.
  IdentTable idents;
  /// The stream.
  TokenStream ts;
} StreamFixture;

/// Start a stream on \p src, with \p files for its #include directives.
///
/// \param f The fixture to initialize.
/// \param targetName The name of the target given to the preprocessor and to the stream, or NULL
///   for none.
/// \param files The files (see PPFixture_setFiles()), or NULL for no handler.
/// \param fileCount The number of \p files.
/// \param expandPack Whether to have the preprocessor expand the operand of #pragma pack (see
///   TokenStream_registerPragmas()), as the driver does.
/// \param src The NUL-terminated source.
void StreamFixture_initWithFiles(
    StreamFixture *f,
    const char *targetName,
    const PPTestFile *files,
    size_t fileCount,
    bool expandPack,
    const char *src);

/// Start a stream on \p src, the operand of #pragma pack expanded.
///
/// \param f The fixture to initialize.
/// \param targetName The name of the target given to the preprocessor and to the stream, or NULL
///   for none.
/// \param src The NUL-terminated source.
void StreamFixture_init(StreamFixture *f, const char *targetName, const char *src);

/// Release everything in \p f.
///
/// \param f The fixture.
void StreamFixture_done(StreamFixture *f);

#endif // STREAMFIXTURE_H
