#include "FileReader.h"
#include "HostFileAccess.h"
#include "IncludeSearch.h"
#include "PP.h"
#include "PPInclude.h"
#include "ParseHostFloat.h"
#include "ParseHostInt.h"
#include "ParseString.h"
#include "PrintPreprocessed.h"
#include "SourceMgr.h"
#include "StringBuffer.h"
#include "xmalloc.h"

#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/// What the driver does with the source file.
enum Mode {
  /// Check the tokens (-c, the default).
  MODE_COMPILER,
  /// Print the preprocessed source to stdout (-E).
  MODE_PREPROCESSOR,
};

/// Compile mode: there is no parser yet, so only check the tokens. String literals and numbers
/// are parsed to report their errors, and a TOK_OTHER is an error (it is a valid pp-token, but
/// not a token, C11 6.4p2). Pragma runs are skipped without checking their tokens.
///
/// \param pp The preprocessor, started on the source file.
/// \param debug Whether to print every token except white space and new-lines to stderr, with
///   PrintPreprocessed_debugToken().
static void compile(PP *pp, bool debug) {
  const Token *tok;
  while ((tok = PP_next(pp))->kind != TOK_EOF) {
    if (tok->kind == TOK_WHITESPACE || tok->kind == TOK_EOL)
      continue;

    if (debug)
      PrintPreprocessed_debugToken(PP_getSourceMgr(pp), tok);

    // The pragmas are not checked: skip to the end of the run.
    if (tok->kind == TOK_PRAGMA) {
      while ((tok = PP_next(pp))->kind != TOK_PRAGMA_END) {
        if (debug && tok->kind != TOK_WHITESPACE)
          PrintPreprocessed_debugToken(PP_getSourceMgr(pp), tok);
      }
      if (debug)
        PrintPreprocessed_debugToken(PP_getSourceMgr(pp), tok);
      continue;
    }

    // The lexer has already reported the error of a malformed token.
    if (tok->flags & TOKEN_FLAG_ERROR)
      continue;

    if (tok->kind == TOK_STRING) {
      StringBuffer strBuf;
      StringBuffer_init(&strBuf);
      ParseString_parseLiteral(PP_getSourceMgr(pp), tok->range, false, &strBuf);
      StringBuffer_done(&strBuf);
    } else if (tok->kind == TOK_NUMBER) {
      if (tok->flags & TOKEN_FLAG_FLOATING) {
        ParsedFloat num;
        ParseHostFloat_parse(PP_getSourceMgr(pp), tok->range, &num);
      } else {
        ParsedInt num;
        ParseHostInt_parse(PP_getSourceMgr(pp), tok->range, &num);
      }
    } else if (tok->kind == TOK_OTHER) {
      SourceMgr_reportErrorWithRange(
          PP_getSourceMgr(pp),
          tok->range,
          "stray '%.*s' in program",
          (int)SMRange_size(tok->range),
          tok->range.start);
    }
  }
}

/// Add a buffer holding the #define directive of a -D option to \p sm and run it through \p pp.
/// Each -D gets its own buffer, so that a value ending in a backslash or starting a comment
/// cannot reach the next one.
///
/// \param pp The preprocessor, with no active buffer.
/// \param sm Its source manager, which takes ownership of the buffer.
/// \param name The file name of the buffer.
/// \param def The text of the option after -D: MACRO or MACRO=VALUE.
static void runCommandLineDefine(PP *pp, SourceMgr *sm, UniqString *name, const char *def) {
  StringBuffer text;
  StringBuffer_initFromCString(&text, "#define ");
  const char *eq = strchr(def, '=');
  if (eq) {
    StringBuffer_appendSequence(&text, def, eq);
    StringBuffer_pushBack(&text, ' ');
    StringBuffer_append(&text, eq + 1);
  } else {
    // -DMACRO defines it as 1, like other C compilers.
    StringBuffer_append(&text, def);
    StringBuffer_append(&text, " 1");
  }
  // The space keeps a final backslash from splicing the new-line (C11 5.1.1.2p1 phase 2).
  StringBuffer_append(&text, " \n");

  size_t len;
  char *data = StringBuffer_steal(&text, &len);
  StringBuffer_done(&text);
  BufferZ bufZ;
  BufferZ_init(&bufZ, data, data + len, BufferZ_standardMallocDestructor, NULL);
  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(sb, &bufZ, name, NULL);
  SourceMgr_addBuffer(sm, sb);

  // The directive produces no tokens.
  PP_start(pp, sb);
  while (PP_next(pp)->kind != TOK_EOF) {
  }
  PP_stop(pp);
}

/// The date and time of translation, as given to PP_setDateTime().
typedef struct DateTime {
  /// Whether the fields are set. If not, the preprocessor keeps its default date and time.
  bool valid;
  /// The year, 0 to 9999.
  int year;
  /// The month, 1 to 12.
  int month;
  /// The day of the month, from 1.
  int day;
  /// The hour, 0 to 23.
  int hour;
  /// The minute, 0 to 59.
  int minute;
  /// The second, 0 to 60.
  int second;
} DateTime;

/// The largest value of SOURCE_DATE_EPOCH: 9999-12-31 23:59:59 UTC, the last second whose year
/// __DATE__ can show in four digits.
#define MAX_SOURCE_DATE_EPOCH UINT64_C(253402300799)

/// \param year A year of the Gregorian calendar.
/// \return true if \p year is a leap year.
static bool isLeapYear(uint64_t year) {
  return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

/// Parse the value of SOURCE_DATE_EPOCH: one or more decimal digits and nothing else, with a
/// value of at most MAX_SOURCE_DATE_EPOCH. The digits are tested one by one, so that no locale
/// is involved.
///
/// \param text The value of the variable.
/// \param seconds Receives the value if the function returns true.
/// \return false if \p text is not a valid value.
static bool parseSourceDateEpoch(const char *text, uint64_t *seconds) {
  if (*text == '\0')
    return false;
  uint64_t value = 0;
  for (const char *p = text; *p; ++p) {
    if (*p < '0' || *p > '9')
      return false;
    unsigned digit = (unsigned)(*p - '0');
    // value * 10 + digit must not exceed the maximum (value never exceeds it, so this cannot
    // overflow).
    if (value > (MAX_SOURCE_DATE_EPOCH - digit) / 10)
      return false;
    value = value * 10 + digit;
  }
  *seconds = value;
  return true;
}

/// Convert a number of seconds since 1970-01-01 00:00:00 UTC to the date and time in UTC, by
/// the rules of the Gregorian calendar (no leap seconds, as in POSIX time).
///
/// \param seconds The number of seconds, at most MAX_SOURCE_DATE_EPOCH.
/// \param dt Receives the date and time.
static void dateTimeFromEpoch(uint64_t seconds, DateTime *dt) {
  static const unsigned monthDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

  uint64_t days = seconds / 86400;
  unsigned secondOfDay = (unsigned)(seconds % 86400);

  uint64_t year = 1970;
  for (;;) {
    unsigned yearDays = isLeapYear(year) ? 366 : 365;
    if (days < yearDays)
      break;
    days -= yearDays;
    ++year;
  }
  unsigned month = 0;
  for (;;) {
    unsigned len = monthDays[month] + (month == 1 && isLeapYear(year) ? 1 : 0);
    if (days < len)
      break;
    days -= len;
    ++month;
  }

  dt->valid = true;
  dt->year = (int)year;
  dt->month = (int)month + 1;
  dt->day = (int)days + 1;
  dt->hour = (int)(secondOfDay / 3600);
  dt->minute = (int)(secondOfDay / 60 % 60);
  dt->second = (int)(secondOfDay % 60);
}

/// Find the date and time of translation: the moment given by the environment variable
/// SOURCE_DATE_EPOCH, in UTC, if it is set; otherwise the current local time. If the current
/// time is not available, or its year is outside 0 to 9999, \p dt is left not valid.
///
/// \param dt Receives the date and time.
/// \return false, after reporting the error to stderr, if SOURCE_DATE_EPOCH is set to an
///   invalid value.
static bool findDateTime(DateTime *dt) {
  dt->valid = false;

  const char *epoch = getenv("SOURCE_DATE_EPOCH");
  if (epoch) {
    uint64_t seconds;
    if (!parseSourceDateEpoch(epoch, &seconds)) {
      fprintf(
          stderr,
          "Error: environment variable 'SOURCE_DATE_EPOCH' ('%s') must be a non-negative "
          "decimal integer <= 253402300799\n",
          epoch);
      return false;
    }
    dateTimeFromEpoch(seconds, dt);
    return true;
  }

  time_t now = time(NULL);
  if (now == (time_t)-1)
    return true;
  const struct tm *tm = localtime(&now);
  if (!tm || tm->tm_year < -1900 || tm->tm_year > 9999 - 1900)
    return true;
  dt->valid = true;
  dt->year = tm->tm_year + 1900;
  dt->month = tm->tm_mon + 1;
  dt->day = tm->tm_mday;
  dt->hour = tm->tm_hour;
  dt->minute = tm->tm_min;
  dt->second = tm->tm_sec;
  return true;
}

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
} IncludeOptions;

/// Compile or preprocess one source file, printing its diagnostics to stderr.
///
/// \param mode Whether to compile or only preprocess.
/// \param debug Whether --debug was given: print every token except white space and new-lines
///   to stderr.
/// \param dateTime The date and time of translation.
/// \param sourcePath The path of the source file.
/// \param defines The texts of the -D options after "-D", processed in order before the source
///   file.
/// \param defineCount The number of \p defines.
/// \param includeOptions The directories to search for included files, and how to report
///   warnings in system headers.
/// \return true on success, false if the file could not be read or errors were reported.
static bool processFile(
    enum Mode mode,
    bool debug,
    const DateTime *dateTime,
    const char *sourcePath,
    const char *const *defines,
    size_t defineCount,
    const IncludeOptions *includeOptions) {
  BufferZ source;
  if (!FileReader_readPath(sourcePath, FILE_READER_DEFAULT, &source)) {
    fprintf(stderr, "Error: cannot read file '%s': %s\n", sourcePath, strerror(errno));
    return false;
  }

  BumpAlloc alloc;
  BumpAlloc_init(&alloc, 4096, 65536, 16384);

  StringTable identTable;
  StringTable_init(&identTable, &alloc);

  StringTable st;
  StringTable_init(&st, &alloc);

  SourceMgr sm;
  SourceMgr_init(&sm);
  SourceMgr_setSystemHeaderWarnings(&sm, includeOptions->systemHeaderWarnings);

  // The search outlives the preprocessor, which uses its handler.
  HostFileAccess hostFileAccess;
  HostFileAccess_init(&hostFileAccess);
  FileAccess fileAccess;
  HostFileAccess_getFileAccess(&hostFileAccess, &fileAccess);
  IncludeSearch includeSearch;
  IncludeSearch_init(&includeSearch, &fileAccess);
  for (size_t i = 0; i < includeOptions->dirCount; ++i) {
    IncludeSearch_addDir(
        &includeSearch,
        includeOptions->dirs[i].group,
        StringRef_fromCString(includeOptions->dirs[i].path));
  }
  uintptr_t mainHandle =
      IncludeSearch_addMainFile(&includeSearch, StringRef_fromCString(sourcePath));
  PPIncludeHandler includeHandler;
  IncludeSearch_getHandler(&includeSearch, &includeHandler);

  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(
      sb, &source, StringTable_getString(&st, StringRef_fromCString(sourcePath)), NULL);
  SourceMgr_addBuffer(&sm, sb);

  PP pp;
  PP_init(&pp, &alloc, &sm, &identTable, &st);
  // Before the first buffer, that of the first -D option.
  PP_setIncludeHandler(&pp, &includeHandler);
  if (dateTime->valid) {
    PP_setDateTime(
        &pp,
        dateTime->year,
        dateTime->month,
        dateTime->day,
        dateTime->hour,
        dateTime->minute,
        dateTime->second);
  }

  UniqString *cmdLineName = StringTable_getString(&st, StringRef_fromCString("<command-line>"));
  for (size_t i = 0; i < defineCount; ++i)
    runCommandLineDefine(&pp, &sm, cmdLineName, defines[i]);

  PP_startFile(&pp, sb, mainHandle);
  if (mode == MODE_COMPILER)
    compile(&pp, debug);
  else
    PrintPreprocessed_run(&pp, debug);
  PP_stop(&pp);

  bool ok = !SourceMgr_hasErrors(&sm);

  PP_done(&pp);
  SourceMgr_done(&sm);
  IncludeSearch_done(&includeSearch);
  HostFileAccess_done(&hostFileAccess);
  StringTable_done(&st);
  StringTable_done(&identTable);
  BumpAlloc_done(&alloc);

  return ok;
}

/// Flush stdout and check that everything written to it was written successfully, reporting
/// an error to stderr if not.
///
/// \return true if the output was written.
static bool finishOutput(void) {
  errno = 0;
  if (fflush(stdout) == 0 && !ferror(stdout))
    return true;
  if (errno)
    fprintf(stderr, "Error: cannot write the output: %s\n", strerror(errno));
  else
    fprintf(stderr, "Error: cannot write the output\n");
  return false;
}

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

/// The driver: parse the options (see -h) and compile or preprocess the source file.
///
/// \return 0 on success, 1 on a bad command line, an invalid SOURCE_DATE_EPOCH, an unreadable
///   source file, an output that could not be written or any error.
int main(int argc, char *argv[]) {
  const char *filename = NULL;
  enum Mode mode = MODE_COMPILER;
  // Whether --debug was given.
  bool debug = false;

  // The texts of the -D options, after "-D".
  const char **defines = xmallocArray((size_t)argc, sizeof(const char *));
  size_t defineCount = 0;
  // The directories of the -I, -iquote, -isystem and -idirafter options.
  IncludeDirOption *includeDirs = xmallocArray((size_t)argc, sizeof(IncludeDirOption));
  IncludeOptions includeOptions = {includeDirs, 0, false};
  int status = -1;

  for (int arg = 1; arg < argc && status < 0; ++arg) {
    const IncludeDirOptionName *dirOption;
    if (strcmp(argv[arg], "-h") == 0 || strcmp(argv[arg], "--help") == 0) {
      printf(
          "Usage: %s [-c | -E] [-D<macro>[=<value>]] [-I<dir>]... [--debug] <source-file>\n",
          argv[0]);
      printf("Options:\n");
      printf("  -c                  Compile the source file (default mode)\n");
      printf("  -E                  Preprocess the source file only, to stdout\n");
      printf("  -D<macro>           Define a macro as 1\n");
      printf("  -D<macro>=<value>   Define a macro as <value> (empty if <value> is empty)\n");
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
      printf("  --debug             Print each token (except white space and new-lines) and its\n");
      printf("                      location to stderr\n");
      printf("Environment:\n");
      printf("  SOURCE_DATE_EPOCH   Seconds since 1970-01-01 00:00:00 UTC: sets __DATE__ and\n");
      printf("                      __TIME__, in UTC; an invalid value is an error\n");
      status = 0;
    } else if (strcmp(argv[arg], "-c") == 0) {
      mode = MODE_COMPILER;
    } else if (strcmp(argv[arg], "-E") == 0) {
      mode = MODE_PREPROCESSOR;
    } else if (strcmp(argv[arg], "--debug") == 0) {
      debug = true;
    } else if (strcmp(argv[arg], "-Wsystem-headers") == 0) {
      includeOptions.systemHeaderWarnings = true;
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
      includeDirs[includeOptions.dirCount].group = dirOption->group;
      includeDirs[includeOptions.dirCount].path = path;
      ++includeOptions.dirCount;
    } else if (strncmp(argv[arg], "-D", 2) == 0) {
      if (argv[arg][2] == '\0') {
        fprintf(stderr, "Error: -D requires an argument\n");
        status = 1;
      } else {
        defines[defineCount++] = argv[arg] + 2;
      }
    } else if (argv[arg][0] == '-') {
      fprintf(stderr, "Unknown option %s\n", argv[arg]);
      fprintf(stderr, "Use -h for help\n");
      status = 1;
    } else if (filename != NULL) {
      fprintf(stderr, "Error: multiple source files specified\n");
      status = 1;
    } else {
      filename = argv[arg];
    }
  }

  if (status < 0 && !filename) {
    fprintf(stderr, "Error: source file not specified\n");
    status = 1;
  }
  DateTime dateTime;
  if (status < 0 && !findDateTime(&dateTime))
    status = 1;
  if (status < 0)
    status = processFile(mode, debug, &dateTime, filename, defines, defineCount, &includeOptions)
        ? 0
        : 1;
  free(includeDirs);
  free(defines);
  if (!finishOutput())
    status = 1;
  return status;
}
