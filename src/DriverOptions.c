/// \file DriverOptions.c
/// Implementation of DriverOptions.

#include "DriverOptions.h"

#include "xmalloc.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/// An option that adds a directory to search for included files.
typedef struct IncludeDirOptionName {
  /// The option, such as "-I"; the directory is joined to it or is the next argument.
  const char *name;
  /// The group it adds the directory to.
  IncludeDirGroup group;
} IncludeDirOptionName;

/// The options that add a directory to search for included files.
static const IncludeDirOptionName s_includeDirOptionNames[] = {
    {"-I", INCLUDE_DIR_ANGLED},
    {"-iquote", INCLUDE_DIR_QUOTE},
    {"-isystem", INCLUDE_DIR_SYSTEM},
    {"-idirafter", INCLUDE_DIR_AFTER},
};

/// \param arg An argument of the command line.
/// \return the option that adds a directory that \p arg starts with, or NULL if there is none.
static const IncludeDirOptionName *findIncludeDirOption(const char *arg) {
  size_t count = sizeof(s_includeDirOptionNames) / sizeof(s_includeDirOptionNames[0]);
  for (size_t i = 0; i < count; ++i) {
    const char *name = s_includeDirOptionNames[i].name;
    if (strncmp(arg, name, strlen(name)) == 0)
      return &s_includeDirOptionNames[i];
  }
  return NULL;
}

/// Find the argument of an option that takes one, either joined to it or as the next argument.
///
/// \param argc The number of arguments.
/// \param argv The arguments.
/// \param arg The index of the option; advanced past the next argument if that is used.
/// \param name The option, for the error message.
/// \param joined The text after the option within its argument, or NULL if the argument can only
///   be the next one.
/// \return the argument, or NULL, after reporting the error to stderr, if \p joined is NULL or
///   empty and there is no next argument.
static const char *
optionArgument(int argc, char *argv[], int *arg, const char *name, const char *joined) {
  if (joined && *joined)
    return joined;
  if (*arg + 1 == argc) {
    fprintf(stderr, "Error: %s requires an argument\n", name);
    return NULL;
  }
  return argv[++*arg];
}

/// The error limit when -ferror-limit= is not given: the one Clang's driver passes.
#define DEFAULT_ERROR_LIMIT 19

/// Parse a decimal number that fits an unsigned int.
///
/// \param text The text: one or more decimal digits and nothing else.
/// \param value Receives the number.
/// \return false, leaving \p value unchanged, if \p text is not such a number.
static bool parseUnsigned(const char *text, unsigned *value) {
  if (*text == '\0')
    return false;
  unsigned result = 0;
  for (; *text; ++text) {
    if (*text < '0' || *text > '9')
      return false;
    unsigned digit = (unsigned)(*text - '0');
    if (result > (UINT_MAX - digit) / 10)
      return false;
    result = result * 10 + digit;
  }
  *value = result;
  return true;
}

int DriverOptions_init(DriverOptions *opts, int argc, char *argv[]) {
  opts->filename = NULL;
  opts->mode = MODE_COMPILER;
  opts->debug = false;
  opts->tokenStreamOnly = false;
  opts->parseBodies = false;
  opts->dumpDecls = false;
  opts->layoutAsserts = false;
  opts->bitFieldObjects = false;
  opts->dumpMacros = false;
  opts->undef = false;
  opts->verbose = false;
  opts->pedantic = false;
  opts->pedanticErrors = false;
  opts->noWarnings = false;
  opts->errorLimit = DEFAULT_ERROR_LIMIT;
  opts->target = Target_getHost();
  opts->targetOption = NULL;
  opts->hasTargetVersion = false;
  opts->targetVersion = TARGET_MACOS_DEFAULT_VERSION;
  opts->minVersionOption = NULL;
  opts->macros_ = xmallocArray((size_t)argc, sizeof(MacroOption));
  opts->macros = opts->macros_;
  opts->macroCount = 0;
  opts->includeDirs_ = xmallocArray((size_t)argc, sizeof(IncludeDirOption));
  opts->includeOptions.dirs = opts->includeDirs_;
  opts->includeOptions.dirCount = 0;
  opts->includeOptions.systemHeaderWarnings = false;
  opts->includeOptions.noStdInc = false;
  opts->includeOptions.noStdLibInc = false;
  opts->includeOptions.resourceDir = NULL;
  // -isysroot wins over --sysroot whatever their order, so both are kept until the end.
  const char *sysroot = "";
  bool hasSysroot = false;
  const char *isysroot = NULL;
  // -E wins over -fsyntax-only and -c, and -fsyntax-only over -c, whatever their order, as in
  // Clang: the mode is decided at the end from which of them were given.
  bool preprocessOnly = false;
  bool syntaxOnly = false;
  int status = -1;

  for (int arg = 1; arg < argc && status < 0; ++arg) {
    const IncludeDirOptionName *dirOption;
    if (strcmp(argv[arg], "-h") == 0 || strcmp(argv[arg], "--help") == 0) {
      printf(
          "Usage: %s [-c | -E | -fsyntax-only] [-dM] [-D<macro>[=<value>]] [-U<macro>] "
          "[-I<dir>]... [-nostdinc] [-nostdlibinc] [--sysroot <dir>] [-isysroot <dir>] "
          "[-resource-dir <dir>] [--target=<name>] [-mmacosx-version-min=<version>] [-undef] "
          "[-pedantic] [-pedantic-errors] [-w] [-ferror-limit=<n>] [-v] [--debug] "
          "<source-file>\n",
          argv[0]);
      printf("Options:\n");
      printf("  -c                  Compile the source file (default mode)\n");
      printf("  -E                  Preprocess the source file only, to stdout\n");
      printf("  -fsyntax-only       Check the source file and produce no output; it overrides\n");
      printf("                      -c, and is ignored with -E, with a warning\n");
      printf("  -dM                 With -E, print a #define for every macro defined at the end\n");
      printf("                      of the input, sorted by name, instead of the preprocessed\n");
      printf("                      text\n");
      printf("  -D<macro>, -D <macro>\n");
      printf("                      Define a macro as 1\n");
      printf("  -D<macro>=<value>, -D <macro>=<value>\n");
      printf("                      Define a macro as <value> (empty if <value> is empty)\n");
      printf("  -U<macro>, -U <macro>\n");
      printf("                      Undefine a macro; -D and -U take effect in their order\n");
      printf("  -I<dir>, -I <dir>   Search <dir> for #include \"...\" and #include <...>\n");
      printf("  -iquote<dir>, -iquote <dir>\n");
      printf("                      Search <dir> for #include \"...\" only, before the -I\n");
      printf("                      directories\n");
      printf("  -isystem<dir>, -isystem <dir>\n");
      printf("                      Search <dir> after the -I directories; its headers are\n");
      printf("                      system headers\n");
      printf("  -idirafter<dir>, -idirafter <dir>\n");
      printf("                      Search <dir> last; its headers are system headers\n");
      printf("  -Wsystem-headers    Report warnings in system headers\n");
      printf("  -pedantic           Warn about every extension, also those not warned about by\n");
      printf("                      default\n");
      printf("  -pedantic-errors    Like -pedantic, but the extensions are errors\n");
      printf("  -w                  Report no warnings, nor the errors of -pedantic-errors\n");
      printf("  -ferror-limit=<n>   After <n> errors, report a fatal error and nothing more\n");
      printf("                      (default 19; 0: no limit)\n");
      printf("  -nostdinc           Do not search the default directories (subc's own headers\n");
      printf("                      and the C library's)\n");
      printf("  -nostdlibinc        Of the default directories, search only subc's own headers\n");
      printf("  --sysroot=<dir>, --sysroot <dir>\n");
      printf("                      Search the C library's default directories under <dir>;\n");
      printf("                      for a macOS target, <dir> is the SDK\n");
      printf("  -isysroot<dir>, -isysroot <dir>\n");
      printf("                      Like --sysroot, which it overrides; for a macOS target, a\n");
      printf("                      <dir> at which nothing exists gets a warning\n");
      printf("  -resource-dir <dir>, -resource-dir=<dir>\n");
      printf("                      Find subc's own headers in <dir>/include instead of\n");
      printf("                      ../lib/subc/include relative to the directory of subc\n");
      printf("  --target=<name>     Preprocess for the target <name> (x86_64-linux-gnu,\n");
      printf("                      aarch64-linux-gnu, arm64-apple-macos, x86_64-apple-macos);\n");
      printf("                      the default is the host, or no target on a host subc has\n");
      printf("                      no description of. A macOS name may end in a version, the\n");
      printf("                      deployment target (arm64-apple-macos14.2)\n");
      printf("  -mmacosx-version-min=<version>, -mmacos-version-min=<version>\n");
      printf("                      The deployment target of a macOS target, the oldest version\n");
      printf("                      of macOS the code is for, unless the target name has one;\n");
      printf("                      by default the one the SDK's SDKSettings.json names, or\n");
      printf("                      11.0. Ignored, with a warning, for another target or none\n");
      printf("  -undef              Do not predefine the macros of the target and __subc__\n");
      printf("  -v                  Print the directories #include searches to stderr\n");
      printf("  --debug             Print each token (except white space and new-lines) and its\n");
      printf("                      location to stderr\n");
      printf("Environment:\n");
      printf("  SOURCE_DATE_EPOCH   Seconds since 1970-01-01 00:00:00 UTC: sets __DATE__ and\n");
      printf("                      __TIME__, in UTC; an invalid value is an error\n");
      printf("  MACOSX_DEPLOYMENT_TARGET\n");
      printf("                      The deployment target of a macOS target when neither the\n");
      printf("                      target name nor -mmacosx-version-min= gives one; ignored if\n");
      printf("                      empty, and for another target\n");
      printf("  SDKROOT             The SDK of a macOS target when neither --sysroot nor\n");
      printf("                      -isysroot is given, if it is an absolute path other than /\n");
      printf("                      to a directory; otherwise, on a macOS host, the one that\n");
      printf("                      xcrun --show-sdk-path names. Ignored for another target\n");
      status = 0;
    } else if (strcmp(argv[arg], "-c") == 0) {
      // The default mode: it can only lose to the others.
    } else if (strcmp(argv[arg], "-E") == 0) {
      preprocessOnly = true;
    } else if (strcmp(argv[arg], "-fsyntax-only") == 0) {
      syntaxOnly = true;
    } else if (strcmp(argv[arg], "--debug") == 0) {
      opts->debug = true;
    } else if (strcmp(argv[arg], "-Xsubc-token-stream") == 0) {
      // Hidden, for the tests: not in the help text.
      opts->tokenStreamOnly = true;
    } else if (strcmp(argv[arg], "-Xsubc-parse-bodies") == 0) {
      opts->parseBodies = true;
    } else if (strcmp(argv[arg], "-Xsubc-dump-decls") == 0) {
      opts->dumpDecls = true;
    } else if (strcmp(argv[arg], "-Xsubc-layout-asserts") == 0) {
      opts->layoutAsserts = true;
    } else if (strcmp(argv[arg], "-Xsubc-bit-field-objects") == 0) {
      opts->bitFieldObjects = true;
    } else if (strcmp(argv[arg], "-dM") == 0) {
      opts->dumpMacros = true;
    } else if (strcmp(argv[arg], "-undef") == 0) {
      opts->undef = true;
    } else if (strcmp(argv[arg], "-v") == 0) {
      opts->verbose = true;
    } else if (strcmp(argv[arg], "-nostdinc") == 0) {
      opts->includeOptions.noStdInc = true;
    } else if (strcmp(argv[arg], "-nostdlibinc") == 0) {
      opts->includeOptions.noStdLibInc = true;
    } else if (strncmp(argv[arg], "--sysroot=", 10) == 0) {
      sysroot = argv[arg] + 10;
      hasSysroot = true;
    } else if (strcmp(argv[arg], "--sysroot") == 0) {
      const char *dir = optionArgument(argc, argv, &arg, "--sysroot", NULL);
      if (dir) {
        sysroot = dir;
        hasSysroot = true;
      } else {
        status = 1;
      }
    } else if (strncmp(argv[arg], "-isysroot", 9) == 0) {
      const char *dir = optionArgument(argc, argv, &arg, "-isysroot", argv[arg] + 9);
      if (dir)
        isysroot = dir;
      else
        status = 1;
    } else if (strcmp(argv[arg], "-resource-dir") == 0) {
      const char *dir = optionArgument(argc, argv, &arg, "-resource-dir", NULL);
      if (dir)
        opts->includeOptions.resourceDir = dir;
      else
        status = 1;
    } else if (strncmp(argv[arg], "-resource-dir=", 14) == 0) {
      if (argv[arg][14] != '\0') {
        opts->includeOptions.resourceDir = argv[arg] + 14;
      } else {
        fprintf(stderr, "Error: -resource-dir requires an argument\n");
        status = 1;
      }
    } else if (strncmp(argv[arg], "--target=", 9) == 0) {
      const char *name = argv[arg] + 9;
      bool hasVersion = false;
      opts->target =
          Target_findWithVersion(StringRef_fromCString(name), &opts->targetVersion, &hasVersion);
      opts->targetOption = argv[arg];
      opts->hasTargetVersion = hasVersion;
      if (!opts->target) {
        fprintf(stderr, "Error: unknown target '%s'\n", name);
        status = 1;
      }
    } else if (
        strncmp(argv[arg], "-mmacosx-version-min=", 21) == 0 ||
        strncmp(argv[arg], "-mmacos-version-min=", 20) == 0) {
      opts->minVersionOption = argv[arg];
    } else if (strcmp(argv[arg], "-Wsystem-headers") == 0) {
      opts->includeOptions.systemHeaderWarnings = true;
    } else if (strcmp(argv[arg], "-pedantic") == 0) {
      opts->pedantic = true;
    } else if (strcmp(argv[arg], "-pedantic-errors") == 0) {
      opts->pedanticErrors = true;
    } else if (strcmp(argv[arg], "-w") == 0) {
      opts->noWarnings = true;
    } else if (strncmp(argv[arg], "-ferror-limit=", 14) == 0) {
      if (!parseUnsigned(argv[arg] + 14, &opts->errorLimit)) {
        fprintf(stderr, "Error: invalid integral value '%s' in '%s'\n", argv[arg] + 14, argv[arg]);
        status = 1;
      }
    } else if ((dirOption = findIncludeDirOption(argv[arg])) != NULL) {
      const char *path = argv[arg] + strlen(dirOption->name);
      if (*path == '\0') {
        if (arg + 1 == argc) {
          fprintf(stderr, "Error: %s requires an argument\n", dirOption->name);
          status = 1;
          continue;
        }
        path = argv[++arg];
      }
      opts->includeDirs_[opts->includeOptions.dirCount].group = dirOption->group;
      opts->includeDirs_[opts->includeOptions.dirCount].path = path;
      ++opts->includeOptions.dirCount;
    } else if (strncmp(argv[arg], "-D", 2) == 0) {
      const char *def = argv[arg] + 2;
      if (*def == '\0') {
        if (arg + 1 == argc) {
          fprintf(stderr, "Error: -D requires an argument\n");
          status = 1;
          continue;
        }
        def = argv[++arg];
      }
      opts->macros_[opts->macroCount].undef = false;
      opts->macros_[opts->macroCount].text = def;
      ++opts->macroCount;
    } else if (strncmp(argv[arg], "-U", 2) == 0) {
      const char *name = argv[arg] + 2;
      if (*name == '\0') {
        if (arg + 1 == argc) {
          fprintf(stderr, "Error: -U requires an argument\n");
          status = 1;
          continue;
        }
        name = argv[++arg];
      }
      opts->macros_[opts->macroCount].undef = true;
      opts->macros_[opts->macroCount].text = name;
      ++opts->macroCount;
    } else if (argv[arg][0] == '-') {
      fprintf(stderr, "Unknown option %s\n", argv[arg]);
      fprintf(stderr, "Use -h for help\n");
      status = 1;
    } else if (opts->filename != NULL) {
      fprintf(stderr, "Error: multiple source files specified\n");
      status = 1;
    } else {
      opts->filename = argv[arg];
    }
  }

  opts->mode = preprocessOnly ? MODE_PREPROCESSOR : syntaxOnly ? MODE_SYNTAX_ONLY : MODE_COMPILER;
  opts->includeOptions.sysroot = isysroot ? isysroot : sysroot;
  opts->includeOptions.hasSysroot = isysroot != NULL || hasSysroot;
  opts->includeOptions.sysrootFromIsysroot = isysroot != NULL;
  if (status < 0 && opts->dumpMacros && opts->mode != MODE_PREPROCESSOR) {
    fprintf(stderr, "Error: -dM requires -E\n");
    status = 1;
  }
  if (status < 0 && !opts->filename) {
    fprintf(stderr, "Error: source file not specified\n");
    status = 1;
  }
  if (status < 0 && preprocessOnly && syntaxOnly)
    fprintf(stderr, "Warning: argument unused during compilation: '-fsyntax-only'\n");
  return status;
}

void DriverOptions_done(DriverOptions *opts) {
  free(opts->includeDirs_);
  free(opts->macros_);
}
