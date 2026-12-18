/// \file DeploymentTarget.c
/// Implementation of DeploymentTarget.

#include "DeploymentTarget.h"

#include <assert.h>
#include <string.h>

/// \param option A deployment target option as written, -m...-version-min=<version>.
/// \return the text after the '=' of \p option.
static const char *optionValue(const char *option) {
  const char *value = strchr(option, '=');
  assert(value && "the option has the form -m...-version-min=<version>");
  return value + 1;
}

/// \param option A deployment target option as written.
/// \param version A version.
/// \return true if the value of \p option is a well-formed version equal to \p version.
static bool optionEquals(const char *option, TargetVersion version) {
  TargetVersion parsed = {.major = 0, .minor = 0, .patch = 0};
  return TargetVersion_parse(StringRef_fromCString(optionValue(option)), &parsed) &&
      parsed.major == version.major && parsed.minor == version.minor &&
      parsed.patch == version.patch;
}

bool DeploymentTarget_resolve(
    const DeploymentTargetSources *sources,
    TargetVersion *version,
    DeploymentTargetSource *source,
    StringBuffer *warning,
    StringBuffer *error) {
  if (sources->hasNameVersion) {
    assert(sources->targetOption && "a version in the target name comes from --target=");
    if (sources->minVersionOption &&
        !optionEquals(sources->minVersionOption, sources->nameVersion)) {
      StringBuffer_appendSprintf(
          warning,
          "overriding '%s' option with '%s'",
          sources->minVersionOption,
          sources->targetOption);
    }
    *version = sources->nameVersion;
    *source = DEPLOYMENT_TARGET_FROM_NAME;
    return true;
  }

  if (sources->minVersionOption) {
    const char *value = optionValue(sources->minVersionOption);
    if (*value == '\0') {
      StringBuffer_appendSprintf(
          error, "missing version number in '%s'", sources->minVersionOption);
      return false;
    }
    if (!TargetVersion_parse(StringRef_fromCString(value), version)) {
      StringBuffer_appendSprintf(
          error, "invalid version number in '%s'", sources->minVersionOption);
      return false;
    }
    *source = DEPLOYMENT_TARGET_FROM_OPTION;
    return true;
  }

  if (sources->environment && *sources->environment) {
    if (!TargetVersion_parse(StringRef_fromCString(sources->environment), version)) {
      StringBuffer_appendSprintf(
          error, "invalid version number in 'MACOSX_DEPLOYMENT_TARGET=%s'", sources->environment);
      return false;
    }
    *source = DEPLOYMENT_TARGET_FROM_ENVIRONMENT;
    return true;
  }

  if (sources->hasSdkVersion) {
    *version = sources->sdkVersion;
    *source = DEPLOYMENT_TARGET_FROM_SDK;
    return true;
  }
  *version = TARGET_MACOS_DEFAULT_VERSION;
  *source = DEPLOYMENT_TARGET_FROM_DEFAULT;
  return true;
}

void DeploymentTarget_describeUnused(const char *minVersionOption, StringBuffer *warning) {
  StringBuffer_appendSprintf(warning, "argument unused during compilation: '%s'", minVersionOption);
}
