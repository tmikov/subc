#ifndef TERMINAL_H
#define TERMINAL_H

/// \file Terminal.h
/// Terminal utilities for querying dimensions and controlling text attributes.
///
/// This module provides functions to query whether a stream is a terminal and its dimensions,
/// and to control text colors and attributes on output streams. All functions are stateless.
///
/// The color/attribute functions write ANSI escape sequences unconditionally: the caller decides
/// whether to use them, typically with Terminal_isTerminal(), so that colors can also be forced
/// on or off. Nothing checks what the terminal actually supports: an ANSI-compatible terminal is
/// assumed, and neither TERM (e.g. TERM=dumb) nor NO_COLOR is consulted.
///
/// Key features:
/// - Query whether a stream is a terminal, and its dimensions, with sensible defaults
/// - Control text colors (normal, red, green)
/// - Control text attributes (bold)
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

/// Checks whether \p stream is connected to a terminal (isatty() on its file descriptor).
///
/// \param stream Stream to check (must not be NULL)
/// \return true if \p stream has a file descriptor that refers to a terminal
bool Terminal_isTerminal(FILE *stream);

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
/// Writes the ANSI escape sequence that resets all text attributes (color, bold, etc.)
/// to their default state. It is written whether or not the stream is a terminal.
///
/// \param stream Output stream to write to (must not be NULL)
void Terminal_setNormal(FILE *stream);

/// Sets text color to red on the given stream.
///
/// Writes the ANSI escape sequence that sets the foreground color to red. It is written
/// whether or not the stream is a terminal.
///
/// \param stream Output stream to write to (must not be NULL)
void Terminal_setRed(FILE *stream);

/// Sets text color to green on the given stream.
///
/// Writes the ANSI escape sequence that sets the foreground color to green. It is written
/// whether or not the stream is a terminal.
///
/// \param stream Output stream to write to (must not be NULL)
void Terminal_setGreen(FILE *stream);

/// Enables bold text attribute on the given stream.
///
/// Writes the ANSI escape sequence that enables bold/bright text. It is written whether or
/// not the stream is a terminal. Bold text remains in effect until explicitly reset with
/// Terminal_setNormal().
///
/// \param stream Output stream to write to (must not be NULL)
void Terminal_setBold(FILE *stream);

#endif // TERMINAL_H
