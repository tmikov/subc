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
/// - Query terminal dimensions with sensible defaults
/// - Control text colors (normal, red, green)
/// - Control text attributes (bold)
/// - Automatic TTY detection for safe output redirection
/// - No initialization or cleanup required

#include <stdio.h>

/// Default terminal dimensions when size cannot be determined
#define TERMINAL_DEFAULT_ROWS 24
#define TERMINAL_DEFAULT_COLUMNS 80

/// Structure containing terminal dimensions
typedef struct TerminalSize {
  /// Number of rows (lines) in the terminal
  int rows;
  /// Number of columns (characters per line) in the terminal
  int columns;
} TerminalSize;

/// Gets the current terminal size.
///
/// Queries the terminal dimensions using ioctl with TIOCGWINSZ. If the
/// query fails (e.g., not connected to a terminal), returns default
/// dimensions of 80 columns by 24 rows.
///
/// This function queries the size on each call, allowing it to detect
/// terminal resize events during program execution.
///
/// \return TerminalSize structure with current or default dimensions
TerminalSize Terminal_getSize(void);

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