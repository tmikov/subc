#ifndef DEPLOYMENT_TARGET_H
#define DEPLOYMENT_TARGET_H

/// \file DeploymentTarget.h
/// The deployment target of a macOS target: the oldest version of macOS the code is for, chosen
/// from the sources that can name it. Part of the driver, not of a library. The functions are
/// pure: they read no environment variable and no file and print nothing; the driver passes
/// what it read and prints what comes back.

#include "StringBuffer.h"
#include "Target.h"

#include <stdbool.h>

/// What can name the deployment target of a macOS target, in the order of precedence.
typedef struct DeploymentTargetSources {
  /// The --target= argument as written (for the warning), or NULL if the target is the host's.
  const char *targetOption;
  /// Whether the target name has a version.
  bool hasNameVersion;
  /// The version in the target name, if \c hasNameVersion.
  TargetVersion nameVersion;
  /// The last -mmacosx-version-min= or -mmacos-version-min= argument as written, or NULL.
  const char *minVersionOption;
  /// The value of MACOSX_DEPLOYMENT_TARGET, or NULL if it is not set.
  const char *environment;
  /// Whether the SDK names a default deployment target.
  bool hasSdkVersion;
  /// The SDK's default deployment target, if \c hasSdkVersion.
  TargetVersion sdkVersion;
} DeploymentTargetSources;

/// The source that decided the deployment target of a macOS target.
typedef enum DeploymentTargetSource {
  /// The version in the target name.
  DEPLOYMENT_TARGET_FROM_NAME,
  /// The -mmacosx-version-min= or -mmacos-version-min= option.
  DEPLOYMENT_TARGET_FROM_OPTION,
  /// The environment variable MACOSX_DEPLOYMENT_TARGET.
  DEPLOYMENT_TARGET_FROM_ENVIRONMENT,
  /// The SDK's default deployment target.
  DEPLOYMENT_TARGET_FROM_SDK,
  /// TARGET_MACOS_DEFAULT_VERSION, when no other source names a version.
  DEPLOYMENT_TARGET_FROM_DEFAULT,
} DeploymentTargetSource;

/// Decide the deployment target of a macOS target from \p sources. The first source that is
/// present decides, and the ones after it are not looked at: the version in the target name,
/// the option, the variable unless it is empty, the SDK's default, and last
/// TARGET_MACOS_DEFAULT_VERSION. A version in the target name together with the option gives a
/// warning, unless the option's value is a well-formed version equal to the name's (14 equals
/// 14.0.0); a malformed or empty value gets the warning.
///
/// \param sources The sources (\c targetOption must not be NULL if \c hasNameVersion).
/// \param version Receives the deployment target on success.
/// \param source Receives the source that decided, on success.
/// \param warning Receives a warning to print, or stays empty (initialized and empty).
/// \param error Receives the error if the function returns false (initialized and empty).
/// \return false if the source that decides is malformed.
bool DeploymentTarget_resolve(
    const DeploymentTargetSources *sources,
    TargetVersion *version,
    DeploymentTargetSource *source,
    StringBuffer *warning,
    StringBuffer *error);

/// Write the warning for a deployment target option given for a target that is not macOS, or
/// with no target.
///
/// \param minVersionOption The option as written.
/// \param warning Receives the warning (initialized and empty).
void DeploymentTarget_describeUnused(const char *minVersionOption, StringBuffer *warning);

#endif // DEPLOYMENT_TARGET_H
