/// \file DriverOptions.c
/// Implementation of DriverOptions.

#include "DriverOptions.h"

#include "xmalloc.h"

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

int DriverOptions_init(DriverOptions *opts, int argc, char *argv[]) {
  opts->filename = NULL;
  opts->mode = MODE_COMPILER;
  opts->debug = false;
  opts->dumpMacros = false;
  opts->undef = false;
  opts->target = Target_getHost();
  opts->macros_ = xmallocArray((size_t)argc, sizeof(MacroOption));
  opts->macros = opts->macros_;
  opts->macroCount = 0;
  opts->includeDirs_ = xmallocArray((size_t)argc, sizeof(IncludeDirOption));
  opts->includeOptions.dirs = opts->includeDirs_;
  opts->includeOptions.dirCount = 0;
  opts->includeOptions.systemHeaderWarnings = false;
  int status = -1;

  for (int arg = 1; arg < argc && status < 0; ++arg) {
    const IncludeDirOptionName *dirOption;
    if (strcmp(argv[arg], "-h") == 0 || strcmp(argv[arg], "--help") == 0) {
      printf(
          "Usage: %s [-c | -E] [-dM] [-D<macro>[=<value>]] [-U<macro>] [-I<dir>]... "
          "[--target=<name>] [-undef] [--debug] <source-file>\n",
          argv[0]);
      printf("Options:\n");
      printf("  -c                  Compile the source file (default mode)\n");
      printf("  -E                  Preprocess the source file only, to stdout\n");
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
      printf("  --target=<name>     Preprocess for the target <name> (x86_64-linux-gnu,\n");
      printf("                      aarch64-linux-gnu); the default is the host, or no target\n");
      printf("                      on a host subc has no description of\n");
      printf("  -undef              Do not predefine the macros of the target and __subc__\n");
      printf("  --debug             Print each token (except white space and new-lines) and its\n");
      printf("                      location to stderr\n");
      printf("Environment:\n");
      printf("  SOURCE_DATE_EPOCH   Seconds since 1970-01-01 00:00:00 UTC: sets __DATE__ and\n");
      printf("                      __TIME__, in UTC; an invalid value is an error\n");
      status = 0;
    } else if (strcmp(argv[arg], "-c") == 0) {
      opts->mode = MODE_COMPILER;
    } else if (strcmp(argv[arg], "-E") == 0) {
      opts->mode = MODE_PREPROCESSOR;
    } else if (strcmp(argv[arg], "--debug") == 0) {
      opts->debug = true;
    } else if (strcmp(argv[arg], "-dM") == 0) {
      opts->dumpMacros = true;
    } else if (strcmp(argv[arg], "-undef") == 0) {
      opts->undef = true;
    } else if (strncmp(argv[arg], "--target=", 9) == 0) {
      const char *name = argv[arg] + 9;
      opts->target = Target_find(StringRef_fromCString(name));
      if (!opts->target) {
        fprintf(stderr, "Error: unknown target '%s'\n", name);
        status = 1;
      }
    } else if (strcmp(argv[arg], "-Wsystem-headers") == 0) {
      opts->includeOptions.systemHeaderWarnings = true;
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

  if (status < 0 && opts->dumpMacros && opts->mode != MODE_PREPROCESSOR) {
    fprintf(stderr, "Error: -dM requires -E\n");
    status = 1;
  }
  if (status < 0 && !opts->filename) {
    fprintf(stderr, "Error: source file not specified\n");
    status = 1;
  }
  return status;
}

void DriverOptions_done(DriverOptions *opts) {
  free(opts->includeDirs_);
  free(opts->macros_);
}
