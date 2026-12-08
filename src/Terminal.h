#ifndef TERMINAL_H
#define TERMINAL_H

/// \file Terminal.h
/// Terminal utilities for querying dimensions and controlling text attributes.
///
/// This module provides functions to query terminal dimensions and control
/// text colors and attributes on output streams. All functions are stateless
/// and check terminal capabilities on each call. Color/attribute functions
/// only emit ANSI escape codes when the output stream is connected to a TTY.
///
/// Key features:
/// - Query the dimensions of a stream's terminal, with sensible defaults
/// - Control text colors (normal, red, green)
/// - Control text attributes (bold)
/// - Automatic TTY detection for safe output redirection
/// - No initialization or cleanup required

#include <stdbool.h>
#include <stdio.h>

/// Default number of rows, reported when the real count cannot be determined.
#define TERMINAL_DEFAULT_ROWS 24
/// Default number of columns, reported when the real count cannot be determined.
#define TERMINAL_DEFAULT_COLUMNS 80

/// Structure containing terminal dimensions
typedef struct TerminalSize {
  /// Number of rows (lines) in the terminal
  int rows;
  /// Number of columns (characters per line) in the terminal
  int columns;
} TerminalSize;

/// Gets the size of the terminal that \p stream writes to.
///
/// Queries the terminal of \p stream's file descriptor with ioctl(TIOCGWINSZ). Each dimension
/// that cannot be determined (\p stream is not a terminal, the query fails or the terminal
/// reports it as 0) is set to its default, TERMINAL_DEFAULT_ROWS or TERMINAL_DEFAULT_COLUMNS.
/// The dimensions are independent: a terminal that reports 0 rows still reports its columns.
///
/// The size is queried on each call, so terminal resize events are seen.
///
/// \param stream Output stream whose terminal is queried (must not be NULL)
/// \param size Receives the dimensions (must not be NULL); always fully set
/// \return true if \p stream is a terminal and its column count is known, false if
///   \p size->columns is the default
bool Terminal_getSize(FILE *stream, TerminalSize *size);

/// Resets text attributes to normal on the given stream.
///
/// Writes ANSI escape sequence to reset all text attributes (color, bold, etc.)
/// to their default state. Only writes the escape sequence if the stream is
/// connected to a TTY; otherwise, this function does nothing.
///
/// \param stream Output stream to write to (must not be NULL)
void Terminal_setNormal(FILE *stream);

/// Sets text color to red on the given stream.
///
/// Writes ANSI escape sequence to set foreground color to red. Only writes
/// the escape sequence if the stream is connected to a TTY; otherwise, this
/// function does nothing.
///
/// \param stream Output stream to write to (must not be NULL)
void Terminal_setRed(FILE *stream);

/// Sets text color to green on the given stream.
///
/// Writes ANSI escape sequence to set foreground color to green. Only writes
/// the escape sequence if the stream is connected to a TTY; otherwise, this
/// function does nothing.
///
/// \param stream Output stream to write to (must not be NULL)
void Terminal_setGreen(FILE *stream);

/// Enables bold text attribute on the given stream.
///
/// Writes ANSI escape sequence to enable bold/bright text. Only writes
/// the escape sequence if the stream is connected to a TTY; otherwise, this
/// function does nothing. Note that bold text remains in effect until
/// explicitly reset with Terminal_setNormal().
///
/// \param stream Output stream to write to (must not be NULL)
void Terminal_setBold(FILE *stream);

#endif // TERMINAL_H
