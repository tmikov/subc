#include "DeploymentTarget.h"
#include "DriverOptions.h"
#include "FileReader.h"
#include "HostFileAccess.h"
#include "IncludeDefaults.h"
#include "IncludeSearch.h"
#include "PP.h"
#include "PPInclude.h"
#include "ParseHostFloat.h"
#include "ParseHostInt.h"
#include "ParseString.h"
#include "PrintPreprocessed.h"
#include "ResourceDir.h"
#include "SourceMgr.h"
#include "StringBuffer.h"
#include "Target.h"
#include "xmalloc.h"

#include <errno.h>
#include <float.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/// \param format A floating-point format.
/// \return true if long double has the format \p format on the machine subc runs on.
static bool isHostLongDoubleFormat(TargetFloatFormat format) {
  switch (format) {
  case TARGET_FLOAT_IEEE_SINGLE:
    return LDBL_MANT_DIG == 24 && LDBL_MAX_EXP == 128;
  case TARGET_FLOAT_IEEE_DOUBLE:
    return LDBL_MANT_DIG == 53 && LDBL_MAX_EXP == 1024;
  case TARGET_FLOAT_X87_EXTENDED:
    return LDBL_MANT_DIG == 64 && LDBL_MAX_EXP == 16384;
  case TARGET_FLOAT_IEEE_QUAD:
    return LDBL_MANT_DIG == 113 && LDBL_MAX_EXP == 16384;
  }
  return false;
}

/// Check a floating constant. Its value is computed in the host's format of its type, so that
/// one too large or too small for the type is diagnosed; float and double have the same format
/// on every target. For long double, whose format may differ, only the form of the constant is
/// checked unless \p checkLongDoubleRange.
///
/// \param sm The source manager.
/// \param range The constant.
/// \param checkLongDoubleRange Whether long double has the same format on the target as on the
///   machine subc runs on.
static void checkFloatingConstant(SourceMgr *sm, SMRange range, bool checkLongDoubleRange) {
  ParsedFloatKind kind;
  if (!checkLongDoubleRange &&
      (!ParseHostFloat_validate(sm, range, &kind) || kind == PARSED_LDOUBLE))
    return;
  ParsedFloat num;
  ParseHostFloat_parse(sm, range, &num);
}

/// Compile mode: there is no parser yet, so only check the tokens. String literals and numbers
/// are parsed to report their errors, and a TOK_OTHER is an error (it is a valid pp-token, but
/// not a token, C11 6.4p2). Pragma runs are skipped without checking their tokens.
///
/// \param pp The preprocessor, started on the source file.
/// \param target The target, or NULL.
/// \param debug Whether to print every token except white space and new-lines to stderr, with
///   PrintPreprocessed_debugToken().
static void compile(PP *pp, const Target *target, bool debug) {
  // The range of a long double constant is checked in the format of the machine subc runs on,
  // which is meaningful only if the target's is the same.
  bool checkLongDoubleRange = !target || isHostLongDoubleFormat(target->longDoubleFormat);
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
        checkFloatingConstant(PP_getSourceMgr(pp), tok->range, checkLongDoubleRange);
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

/// Add a buffer holding \p text to \p sm and run it through \p pp. The text must consist of
/// directives, which produce no tokens.
///
/// \param pp The preprocessor, with no active buffer.
/// \param sm Its source manager, which takes ownership of the buffer.
/// \param name The file name of the buffer.
/// \param text The text; its contents are taken, leaving it empty.
/// \param isSystemHeader Whether the buffer is a system header, as the <built-in> buffer is:
///   there the predefined macros may define names the preprocessor reserves.
static void
runDirectives(PP *pp, SourceMgr *sm, UniqString *name, StringBuffer *text, bool isSystemHeader) {
  size_t len;
  char *data = StringBuffer_steal(text, &len);
  BufferZ bufZ;
  BufferZ_init(&bufZ, data, data + len, BufferZ_standardMallocDestructor, NULL);
  SourceBuffer *sb = xmalloc(sizeof(SourceBuffer));
  SourceBuffer_init(sb, &bufZ, name, NULL);
  SourceBuffer_setSystemHeader(sb, isSystemHeader);
  SourceMgr_addBuffer(sm, sb);

  PP_start(pp, sb);
  while (PP_next(pp)->kind != TOK_EOF) {
  }
  PP_stop(pp);
}

/// Add a buffer holding the #define directive of a -D option, or the #undef directive of a -U
/// option, to \p sm and run it through \p pp. Each option gets its own buffer, so that a value
/// ending in a backslash or starting a comment cannot reach the next one.
///
/// \param pp The preprocessor, with no active buffer.
/// \param sm Its source manager, which takes ownership of the buffer.
/// \param name The file name of the buffer.
/// \param option The option.
static void
runCommandLineMacro(PP *pp, SourceMgr *sm, UniqString *name, const MacroOption *option) {
  StringBuffer text;
  const char *def = option->text;
  const char *eq;
  if (option->undef) {
    StringBuffer_initFromCString(&text, "#undef ");
    StringBuffer_append(&text, def);
  } else if ((eq = strchr(def, '=')) != NULL) {
    StringBuffer_initFromCString(&text, "#define ");
    StringBuffer_appendSequence(&text, def, eq);
    StringBuffer_pushBack(&text, ' ');
    StringBuffer_append(&text, eq + 1);
  } else {
    // -DMACRO defines it as 1, like other C compilers.
    StringBuffer_initFromCString(&text, "#define ");
    StringBuffer_append(&text, def);
    StringBuffer_append(&text, " 1");
  }
  // The space keeps a final backslash from splicing the new-line (C11 5.1.1.2p1 phase 2).
  StringBuffer_append(&text, " \n");
  runDirectives(pp, sm, name, &text, false);
  StringBuffer_done(&text);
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

/// Decide the deployment target of a macOS target from the command line and the environment
/// variable MACOSX_DEPLOYMENT_TARGET, printing a warning or an error to stderr. For another
/// target, or for none, the variable is not read, and a deployment target option is only warned
/// about.
///
/// \param opts The options of the command line.
/// \param version Receives the deployment target of a macOS target; otherwise unchanged.
/// \return false, after reporting the error to stderr, if the source that decides is malformed.
static bool resolveDeploymentTarget(const DriverOptions *opts, TargetVersion *version) {
  StringBuffer warning;
  StringBuffer_init(&warning);
  bool ok = true;
  if (opts->target && opts->target->os == TARGET_SYS_MACOS) {
    DeploymentTargetSources sources;
    sources.targetOption = opts->targetOption;
    sources.hasNameVersion = opts->hasTargetVersion;
    sources.nameVersion = opts->targetVersion;
    sources.minVersionOption = opts->minVersionOption;
    sources.environment = getenv("MACOSX_DEPLOYMENT_TARGET");
    sources.hasSdkVersion = false;
    sources.sdkVersion = TARGET_MACOS_DEFAULT_VERSION;
    StringBuffer error;
    StringBuffer_init(&error);
    DeploymentTargetSource source = DEPLOYMENT_TARGET_FROM_DEFAULT;
    ok = DeploymentTarget_resolve(&sources, version, &source, &warning, &error);
    if (!ok)
      fprintf(stderr, "Error: %s\n", error.data);
    StringBuffer_done(&error);
  } else if (opts->minVersionOption) {
    DeploymentTarget_describeUnused(opts->minVersionOption, &warning);
  }
  if (warning.length)
    fprintf(stderr, "Warning: %s\n", warning.data);
  StringBuffer_done(&warning);
  return ok;
}

/// Add the directories of the command line to \p is, then the default directories of the
/// target unless -nostdinc was given.
///
/// \param opts The options of the command line.
/// \param argv0 argv[0] of the process, to find the resource directory.
/// \param is The search, with no directories.
/// \param missing With -v, receives the path of subc's own include directory if one was formed
///   and does not exist; otherwise stays empty (initialized and empty).
static void addIncludeDirs(
    const DriverOptions *opts,
    const char *argv0,
    IncludeSearch *is,
    StringBuffer *missing) {
  const IncludeOptions *includeOptions = &opts->includeOptions;
  for (size_t i = 0; i < includeOptions->dirCount; ++i) {
    IncludeSearch_addDir(
        is, includeOptions->dirs[i].group, StringRef_fromCString(includeOptions->dirs[i].path));
  }
  if (includeOptions->noStdInc)
    return;

  StringBuffer resourceDir;
  StringBuffer_init(&resourceDir);
  if (includeOptions->resourceDir)
    StringBuffer_append(&resourceDir, includeOptions->resourceDir);
  else
    ResourceDir_find(argv0, &resourceDir);
  StringRef resourceDirRef = StringRef_fromData(resourceDir.data, resourceDir.length);
  if (opts->verbose && resourceDir.length && !ResourceDir_hasInclude(resourceDirRef)) {
    StringBuffer_appendStringBuffer(missing, &resourceDir);
    StringBuffer_append(missing, "/include");
  }
  IncludeDefaults_add(
      is,
      opts->target,
      resourceDirRef,
      StringRef_fromCString(includeOptions->sysroot),
      includeOptions->noStdLibInc ? INCLUDE_DEFAULTS_OWN : INCLUDE_DEFAULTS_ALL);
  StringBuffer_done(&resourceDir);
}

/// Print the directories that \p is searches to stderr, in the form GCC and Clang print for
/// -v: the directory of subc's own headers if it does not exist, the quote directories after
/// one line, the others in search order after another, each directory on its own line after
/// one space, and a closing line.
///
/// \param is The search; this fixes its lists.
/// \param missing The path of subc's own include directory if it does not exist, otherwise
///   empty.
static void printSearchList(IncludeSearch *is, const StringBuffer *missing) {
  if (missing->length)
    fprintf(stderr, "ignoring nonexistent directory \"%s\"\n", missing->data);
  size_t count = IncludeSearch_getDirCount(is);
  // The quote directories come first in the lists.
  size_t i = 0;
  IncludeDirGroup group;
  fprintf(stderr, "#include \"...\" search starts here:\n");
  for (; i < count; ++i) {
    StringRef dir = IncludeSearch_getDir(is, i, &group);
    if (group != INCLUDE_DIR_QUOTE)
      break;
    fprintf(stderr, " %.*s\n", (int)dir.length, dir.data);
  }
  fprintf(stderr, "#include <...> search starts here:\n");
  for (; i < count; ++i) {
    StringRef dir = IncludeSearch_getDir(is, i, NULL);
    fprintf(stderr, " %.*s\n", (int)dir.length, dir.data);
  }
  fprintf(stderr, "End of search list.\n");
}

/// Compile or preprocess one source file, printing its diagnostics to stderr.
///
/// \param opts The options of the command line.
/// \param argv0 argv[0] of the process, to find the resource directory.
/// \param deploymentTarget The deployment target, used only for a macOS target.
/// \param dateTime The date and time of translation.
/// \return true on success, false if the file could not be read or errors were reported.
static bool processFile(
    const DriverOptions *opts,
    const char *argv0,
    const TargetVersion *deploymentTarget,
    const DateTime *dateTime) {
  const char *sourcePath = opts->filename;
  const IncludeOptions *includeOptions = &opts->includeOptions;

  // The search outlives the preprocessor, which uses its handler.
  HostFileAccess hostFileAccess;
  HostFileAccess_init(&hostFileAccess);
  FileAccess fileAccess;
  HostFileAccess_getFileAccess(&hostFileAccess, &fileAccess);
  IncludeSearch includeSearch;
  IncludeSearch_init(&includeSearch, &fileAccess);
  StringBuffer missing;
  StringBuffer_init(&missing);
  addIncludeDirs(opts, argv0, &includeSearch, &missing);
  if (opts->verbose)
    printSearchList(&includeSearch, &missing);
  StringBuffer_done(&missing);

  BufferZ source;
  if (!FileReader_readPath(sourcePath, FILE_READER_DEFAULT, &source)) {
    fprintf(stderr, "Error: cannot read file '%s': %s\n", sourcePath, strerror(errno));
    IncludeSearch_done(&includeSearch);
    HostFileAccess_done(&hostFileAccess);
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
  // Before the first buffer.
  PP_setIncludeHandler(&pp, &includeHandler);
  PP_setTarget(&pp, opts->target);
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

  if (!opts->undef) {
    StringBuffer predefines;
    StringBuffer_init(&predefines);
    Target_writePredefinesFor(opts->target, deploymentTarget, &predefines);
    runDirectives(
        &pp,
        &sm,
        StringTable_getString(&st, StringRef_fromCString("<built-in>")),
        &predefines,
        true);
    StringBuffer_done(&predefines);
  }

  UniqString *cmdLineName = StringTable_getString(&st, StringRef_fromCString("<command-line>"));
  for (size_t i = 0; i < opts->macroCount; ++i)
    runCommandLineMacro(&pp, &sm, cmdLineName, &opts->macros[i]);

  PP_startFile(&pp, sb, mainHandle);
  if (opts->mode == MODE_COMPILER)
    compile(&pp, opts->target, opts->debug);
  else if (opts->dumpMacros)
    PrintPreprocessed_macros(&pp, opts->debug);
  else
    PrintPreprocessed_run(&pp, opts->debug);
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

/// The driver: parse the options (see -h) and compile or preprocess the source file.
///
/// \return 0 on success, 1 on a bad command line, a malformed deployment target, an invalid
///   SOURCE_DATE_EPOCH, an unreadable source file, an output that could not be written or any
///   error.
int main(int argc, char *argv[]) {
  DriverOptions opts;
  int status = DriverOptions_init(&opts, argc, argv);
  // Before anything of the source is read, so that its warning comes before the
  // preprocessor's diagnostics.
  TargetVersion deploymentTarget = TARGET_MACOS_DEFAULT_VERSION;
  if (status < 0 && !resolveDeploymentTarget(&opts, &deploymentTarget))
    status = 1;
  DateTime dateTime;
  if (status < 0 && !findDateTime(&dateTime))
    status = 1;
  if (status < 0)
    status = processFile(&opts, argv[0], &deploymentTarget, &dateTime) ? 0 : 1;
  DriverOptions_done(&opts);
  if (!finishOutput())
    status = 1;
  return status;
}
