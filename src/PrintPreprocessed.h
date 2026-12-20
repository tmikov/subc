#ifndef PRINTPREPROCESSED_H
#define PRINTPREPROCESSED_H

/// \file PrintPreprocessed.h
/// The printers of the driver's preprocess mode (-E): the preprocessed tokens as text, with line
/// markers, or the definitions of the macros (-dM); and the --debug lines of the preprocessor's
/// tokens and of the token stream's. Part of the driver, not of the c99core library.

#include "PP.h"
#include "SourceMgr.h"
#include "TokenStream.h"

#include <stdbool.h>

/// Print a token, at the location of its spelling, and the location of its outermost macro
/// invocation, if it comes from a macro expansion, to stderr (for --debug). Locations are
/// logical, and columns are 1-based, like those of diagnostics.
///
/// \param sm The source manager of the token's buffers.
/// \param tok The token to print (not white space or a new-line).
void PrintPreprocessed_debugToken(SourceMgr *sm, const Token *tok);

/// Print a C token of the token stream to stderr (for --debug in the compile modes, as the
/// parser consumes it, or as the token stream delivers it with -Xsubc-token-stream), as
/// PrintPreprocessed_debugToken() prints a token, with `ctok` and CToken_kindName() instead of
/// `tok` and TokenKind_str(). A string of several pieces is printed at its first piece, followed
/// by a line `  piece` with the location and spelling of each further piece.
///
/// \param sm The source manager of the token's buffers.
/// \param tok The token to print (not TOK_EOF).
void PrintPreprocessed_debugCToken(SourceMgr *sm, const CToken *tok);

/// Preprocess mode (-E): print the preprocessed tokens to stdout, with line markers where the
/// output would otherwise not follow the logical source lines. White space is printed as as many
/// spaces as it is wide up to its first new-line (so a comment becomes spaces), and a space is
/// added between adjacent tokens that would otherwise be read back differently. The output ends
/// with a new-line unless it is empty.
///
/// A pragma run (TOK_PRAGMA to TOK_PRAGMA_END, made by #pragma or by _Pragma) is printed on an
/// output line of its own: `#pragma`, a space and the tokens of the run, with one space for each
/// white space token. An output line that already has tokens is ended first. For its file and
/// line the run counts as being at its TOK_PRAGMA; the tokens after it, even on the same source
/// line, start a new output line, which a line marker brings back to their source line.
///
/// A '#' produced by a macro is not a directive (C11 6.10.3.4p3), but it would start one if it
/// were printed first on a line, even after white space: so it stays on the previous output
/// line, and the rest of its line follows on a new output line after a line marker. Where there
/// is no previous output line to keep it on (it is the first token of the output, or the first
/// after a pragma run), it starts its line after white space: its own, or else a space. A '#'
/// token is then never in the first column, where a reader of preprocessed text (such as GCC's
/// -fpreprocessed, which obeys `#define` there) may take it for a directive; only line markers
/// and #pragma lines start there with '#'.
///
/// When a token that starts a new output line comes from another file than the output is in,
/// line markers leave the files from the output's up to the file the two have in common and
/// enter the files from there down to the token's. A marker that enters a file ends with the
/// flag 1, and one that returns the output to a file with the flag 2; every marker with a file
/// name then ends with the flag 3 if the output is in a system header from it on. A reader of
/// the output requires the marker that returns from a file to name the file the output was
/// under when the file was entered: so before a marker that enters a file, a marker without a
/// flag gives the logical line and file name of the #include if the output is under another
/// file name (or nothing was printed yet), and a marker that returns to a file names the file
/// of the #include, followed by a marker without a flag if the token is under another name. A
/// file that contributes no tokens, and is not on the way to one that does, gets no markers; a
/// '#' kept on the previous output line changes no file. At the end of the output, also after
/// a fatal error, a return marker for every file still entered returns the output to the main
/// file.
///
/// \param pp The preprocessor, started on the source file.
/// \param debug Whether to print every token except white space and new-lines to stderr too,
///   with PrintPreprocessed_debugToken().
void PrintPreprocessed_run(PP *pp, bool debug);

/// Print the macros (-E -dM): preprocess the rest of the input, discarding its tokens, then
/// print to stdout one line `#define ` followed by the definition for every macro that is
/// defined at the end, in the form of PP_formatMacroDefinition(), which leaves out __FILE__,
/// __LINE__, __DATE__ and __TIME__ in their predefined meaning. The lines are sorted by the
/// macro name, byte by byte. The definitions are printed also when the input had errors, after
/// a fatal one too.
///
/// \param pp The preprocessor, started on the source file.
/// \param debug Whether to print every token except white space and new-lines to stderr, with
///   PrintPreprocessed_debugToken(), the tokens of pragma runs included.
void PrintPreprocessed_macros(PP *pp, bool debug);

#endif // PRINTPREPROCESSED_H
