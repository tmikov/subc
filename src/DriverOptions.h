#ifndef DRIVEROPTIONS_H
#define DRIVEROPTIONS_H

/// \file DriverOptions.h
/// The command line of the driver: what the options say, and the help text. Part of the
/// driver, not of a library.

#include "IncludeSearch.h"
#include "Target.h"

#include <stdbool.h>
#include <stddef.h>

/// What the driver does with the source file.
enum Mode {
  /// Run the compiler proper (-c, the default): for now it parses and checks the translation
  /// unit, function bodies included, and produces no output.
  MODE_COMPILER,
  /// Run the compiler proper and produce no output (-fsyntax-only); for now the same as
  /// MODE_COMPILER.
  MODE_SYNTAX_ONLY,
  /// Print the preprocessed source to stdout (-E).
  MODE_PREPROCESSOR,
};

/// A directory given by an option of the command line, to be searched by #include.
typedef struct IncludeDirOption {
  /// The group the option adds the directory to.
  IncludeDirGroup group;
  /// The path of the directory, as given.
  const char *path;
} IncludeDirOption;

/// What the command line says about the search for included files.
typedef struct IncludeOptions {
  /// The directories, in the order of the command line.
  const IncludeDirOption *dirs;
  /// The number of \c dirs.
  size_t dirCount;
  /// Whether warnings in system headers are reported (-Wsystem-headers).
  bool systemHeaderWarnings;
  /// Whether none of the default directories is searched (-nostdinc).
  bool noStdInc;
  /// Whether only subc's own directory of the default directories is searched (-nostdlibinc);
  /// \c noStdInc wins over it.
  bool noStdLibInc;
  /// The sysroot: the directory of -isysroot if it was given, otherwise that of --sysroot, or
  /// an empty string. Never NULL.
  const char *sysroot;
  /// Whether --sysroot or -isysroot was given, also with an empty directory.
  bool hasSysroot;
  /// Whether \c sysroot is the directory of -isysroot (which wins over --sysroot) rather than
  /// that of --sysroot or empty for neither.
  bool sysrootFromIsysroot;
  /// The resource directory of -resource-dir, or NULL to use the one found next to the
  /// executable.
  const char *resourceDir;
} IncludeOptions;

/// A -D or -U option.
typedef struct MacroOption {
  /// Whether it is -U.
  bool undef;
  /// The argument of -D (MACRO or MACRO=VALUE), or the name of -U; joined to the option or
  /// the next argument.
  const char *text;
} MacroOption;

/// The options of the command line.
typedef struct DriverOptions {
  /// The path of the source file, or NULL if none was given.
  const char *filename;
  /// Whether to compile, only check or only preprocess. -fsyntax-only wins over -c, and -E over
  /// both, whatever their order.
  enum Mode mode;
  /// Whether --debug was given.
  bool debug;
  /// Whether -Xsubc-token-stream was given: the compile modes run only the token stream to the
  /// end of the source file, without the parser. A hidden option for the tests, not in the help
  /// text.
  bool tokenStreamOnly;
  /// Whether -Xsubc-dump-decls was given: the compile modes write the dump of the declarations
  /// (see DeclDump.h) to stdout after the parse. A hidden option for the tests, not in the help
  /// text; nothing with -E or -Xsubc-token-stream.
  bool dumpDecls;
  /// Whether -Xsubc-dump-trees was given: the compile modes write the trees of the declarations
  /// and the function bodies (see TreeDump.h) to stdout after the parse, after the dump of the
  /// declarations if both are asked for; nothing after an error. A hidden option for the tests,
  /// not in the help text; nothing with -E or -Xsubc-token-stream.
  bool dumpTrees;
  /// Whether -Xsubc-layout-asserts was given: the compile modes write the layout assertions
  /// (see LayoutAssert.h) to stdout after the parse, after the two dumps if they are asked for.
  /// A hidden option for the tests, not in the help text; nothing with -E or -Xsubc-token-stream.
  bool layoutAsserts;
  /// Whether -Xsubc-bit-field-objects was given: the compile modes write the bit-field objects
  /// (see LayoutAssert.h) to stdout after the parse, after the layout assertions if both are
  /// asked for. A hidden option for the tests, not in the help text; nothing with -E or
  /// -Xsubc-token-stream.
  bool bitFieldObjects;
  /// Whether -dM was given: print the macros instead of the preprocessed text.
  bool dumpMacros;
  /// Whether -undef was given: the macros of the target and __subc__ are not defined.
  bool undef;
  /// Whether -v was given: print the search list to stderr before the source is read.
  bool verbose;
  /// Whether -pedantic was given: the extensions are warnings.
  bool pedantic;
  /// Whether -pedantic-errors was given: the extensions are errors.
  bool pedanticErrors;
  /// Whether -w was given: no warnings.
  bool noWarnings;
  /// The number of errors after which the diagnostics are silenced (-ferror-limit=N; 19 by
  /// default, as Clang's driver), or 0 for no limit.
  unsigned errorLimit;
  /// The target (--target=, or the host by default), or NULL if there is none.
  const Target *target;
  /// The last --target= argument as written, or NULL if the target is the host's.
  const char *targetOption;
  /// Whether the name of the last --target= has a version (arm64-apple-macos14).
  bool hasTargetVersion;
  /// The version in the name of the last --target=, if \c hasTargetVersion.
  TargetVersion targetVersion;
  /// The last -mmacosx-version-min= or -mmacos-version-min= argument as written, or NULL if
  /// there is none. Its value is not checked here.
  const char *minVersionOption;
  /// The -D and -U options, in the order of the command line.
  const MacroOption *macros;
  /// The number of \c macros.
  size_t macroCount;
  /// The directories of the -I, -iquote, -isystem and -idirafter options, -Wsystem-headers and
  /// the options of the default directories.
  IncludeOptions includeOptions;
  /// The storage of \c includeOptions.dirs.
  IncludeDirOption *includeDirs_;
  /// The storage of \c macros.
  MacroOption *macros_;
} DriverOptions;

/// Parse the command line into \p opts. Errors of the command line are reported to stderr; -h
/// and --help print the help text to stdout. DriverOptions_done() must be called whatever the
/// result.
///
/// \param opts The storage to initialize (must not be NULL).
/// \param argc The number of arguments, the program name included.
/// \param argv The arguments; they must outlive \p opts.
/// \return -1 if the driver goes on to process the source file; otherwise the exit status: 0
///   after the help text, 1 after an error.
int DriverOptions_init(DriverOptions *opts, int argc, char *argv[]);

/// Free the storage of \p opts.
///
/// \param opts The options (must not be NULL).
void DriverOptions_done(DriverOptions *opts);

#endif // DRIVEROPTIONS_H
