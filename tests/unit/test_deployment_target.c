/// \file test_deployment_target.c
/// Unit tests for DeploymentTarget: the order of the sources of a macOS deployment target, the
/// warning and the errors, and the warning for the option given for a target that is not macOS.

#include "DeploymentTarget.h"
#include "test_common.h"

#include <stdbool.h>
#include <string.h>

/// The --target= argument of the tests whose name has a version.
#define TARGET_14 "--target=arm64-apple-macos14"

/// \param major The first number.
/// \param minor The second number.
/// \param patch The third number.
/// \return the version major.minor.patch.
static TargetVersion version(unsigned major, unsigned minor, unsigned patch) {
  TargetVersion v = {.major = major, .minor = minor, .patch = patch};
  return v;
}

/// \return sources with nothing present: the host's target, without the option, the variable
///   or the SDK's default.
static DeploymentTargetSources noSources(void) {
  DeploymentTargetSources sources = {
      .targetOption = NULL,
      .hasNameVersion = false,
      .nameVersion = version(0, 0, 0),
      .minVersionOption = NULL,
      .environment = NULL,
      .hasSdkVersion = false,
      .sdkVersion = version(0, 0, 0),
  };
  return sources;
}

/// Add to \p sources the target name `arm64-apple-macos14`.
static void addName14(DeploymentTargetSources *sources) {
  sources->targetOption = TARGET_14;
  sources->hasNameVersion = true;
  sources->nameVersion = version(14, 0, 0);
}

/// Add to \p sources the SDK's default 15.4.
static void addSdk15_4(DeploymentTargetSources *sources) {
  sources->hasSdkVersion = true;
  sources->sdkVersion = version(15, 4, 0);
}

/// \param sb A string buffer.
/// \param expected The expected contents.
/// \return true if \p sb holds exactly \p expected.
static bool bufferIs(const StringBuffer *sb, const char *expected) {
  return sb->length == strlen(expected) && memcmp(sb->data, expected, sb->length) == 0;
}

/// \param sources The sources.
/// \param expectedSource The source expected to decide.
/// \param major The expected first number.
/// \param minor The expected second number.
/// \param patch The expected third number.
/// \param expectedWarning The expected warning, empty for none.
/// \return true if DeploymentTarget_resolve() succeeds on \p sources with the version
///   major.minor.patch, the source \p expectedSource and the warning \p expectedWarning.
static bool resolvesTo(
    const DeploymentTargetSources *sources,
    DeploymentTargetSource expectedSource,
    unsigned major,
    unsigned minor,
    unsigned patch,
    const char *expectedWarning) {
  TargetVersion result = version(1, 1, 1);
  StringBuffer warning;
  StringBuffer_init(&warning);
  StringBuffer error;
  StringBuffer_init(&error);
  DeploymentTargetSource source = expectedSource == DEPLOYMENT_TARGET_FROM_NAME
      ? DEPLOYMENT_TARGET_FROM_DEFAULT
      : DEPLOYMENT_TARGET_FROM_NAME;
  bool ok = DeploymentTarget_resolve(sources, &result, &source, &warning, &error) &&
      source == expectedSource && result.major == major && result.minor == minor &&
      result.patch == patch && bufferIs(&warning, expectedWarning) && error.length == 0;
  StringBuffer_done(&error);
  StringBuffer_done(&warning);
  return ok;
}

/// \param sources The sources.
/// \param expectedError The expected error.
/// \return true if DeploymentTarget_resolve() fails on \p sources with the error
///   \p expectedError and no warning.
static bool failsWith(const DeploymentTargetSources *sources, const char *expectedError) {
  TargetVersion result = version(1, 1, 1);
  StringBuffer warning;
  StringBuffer_init(&warning);
  StringBuffer error;
  StringBuffer_init(&error);
  DeploymentTargetSource source = DEPLOYMENT_TARGET_FROM_DEFAULT;
  bool ok = !DeploymentTarget_resolve(sources, &result, &source, &warning, &error) &&
      bufferIs(&error, expectedError) && warning.length == 0;
  StringBuffer_done(&error);
  StringBuffer_done(&warning);
  return ok;
}

/// Each source decides when it is the only one present; with none, the default 11.0.0.
static void testEachSourceAlone(void) {
  DeploymentTargetSources s = noSources();
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_DEFAULT, 11, 0, 0, ""),
      "with no source the deployment target is 11.0.0");

  s = noSources();
  s.targetOption = "--target=arm64-apple-macos";
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_DEFAULT, 11, 0, 0, ""),
      "a target name without a version decides nothing");

  s = noSources();
  s.targetOption = "--target=x86_64-apple-macosx10.9.5";
  s.hasNameVersion = true;
  s.nameVersion = version(10, 9, 5);
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_NAME, 10, 9, 5, ""),
      "the version in the target name decides");

  s = noSources();
  s.minVersionOption = "-mmacosx-version-min=12.3";
  TEST_ASSERT(resolvesTo(&s, DEPLOYMENT_TARGET_FROM_OPTION, 12, 3, 0, ""), "the option decides");

  s = noSources();
  s.minVersionOption = "-mmacos-version-min=13.1.2";
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_OPTION, 13, 1, 2, ""),
      "the option's other spelling decides");

  s = noSources();
  s.environment = "13.1";
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_ENVIRONMENT, 13, 1, 0, ""), "the variable decides");

  s = noSources();
  addSdk15_4(&s);
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_SDK, 15, 4, 0, ""), "the SDK's default decides");
}

/// Of two sources present, the earlier one in the order decides.
static void testPairsInOrder(void) {
  DeploymentTargetSources s = noSources();
  addName14(&s);
  s.minVersionOption = "-mmacosx-version-min=12.3";
  TEST_ASSERT(
      resolvesTo(
          &s,
          DEPLOYMENT_TARGET_FROM_NAME,
          14,
          0,
          0,
          "overriding '-mmacosx-version-min=12.3' option with '--target=arm64-apple-macos14'"),
      "the name wins over the option, with a warning");

  s = noSources();
  addName14(&s);
  s.environment = "13.1";
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_NAME, 14, 0, 0, ""),
      "the name wins over the variable, silently");

  s = noSources();
  addName14(&s);
  addSdk15_4(&s);
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_NAME, 14, 0, 0, ""),
      "the name wins over the SDK's default");

  s = noSources();
  s.minVersionOption = "-mmacosx-version-min=12.3";
  s.environment = "13.1";
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_OPTION, 12, 3, 0, ""),
      "the option wins over the variable");

  s = noSources();
  s.minVersionOption = "-mmacosx-version-min=12.3";
  addSdk15_4(&s);
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_OPTION, 12, 3, 0, ""),
      "the option wins over the SDK's default");

  s = noSources();
  s.environment = "13.1";
  addSdk15_4(&s);
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_ENVIRONMENT, 13, 1, 0, ""),
      "the variable wins over the SDK's default");

  s = noSources();
  addName14(&s);
  s.minVersionOption = "-mmacosx-version-min=12.3";
  s.environment = "13.1";
  addSdk15_4(&s);
  TEST_ASSERT(
      resolvesTo(
          &s,
          DEPLOYMENT_TARGET_FROM_NAME,
          14,
          0,
          0,
          "overriding '-mmacosx-version-min=12.3' option with '--target=arm64-apple-macos14'"),
      "with every source present the name wins");
}

/// The texts of the warning and of the errors, with the arguments as written.
static void testMessages(void) {
  DeploymentTargetSources s = noSources();
  addName14(&s);
  s.minVersionOption = "-mmacosx-version-min=bogus";
  TEST_ASSERT(
      resolvesTo(
          &s,
          DEPLOYMENT_TARGET_FROM_NAME,
          14,
          0,
          0,
          "overriding '-mmacosx-version-min=bogus' option with '--target=arm64-apple-macos14'"),
      "a malformed option after a name with a version only gets the warning");

  s = noSources();
  addName14(&s);
  s.minVersionOption = "-mmacosx-version-min=";
  TEST_ASSERT(
      resolvesTo(
          &s,
          DEPLOYMENT_TARGET_FROM_NAME,
          14,
          0,
          0,
          "overriding '-mmacosx-version-min=' option with '--target=arm64-apple-macos14'"),
      "an empty option after a name with a version only gets the warning");

  s = noSources();
  addName14(&s);
  s.minVersionOption = "-mmacos-version-min=12.3";
  TEST_ASSERT(
      resolvesTo(
          &s,
          DEPLOYMENT_TARGET_FROM_NAME,
          14,
          0,
          0,
          "overriding '-mmacos-version-min=12.3' option with '--target=arm64-apple-macos14'"),
      "the warning names the option as written");

  s = noSources();
  s.minVersionOption = "-mmacosx-version-min=bogus";
  TEST_ASSERT(
      failsWith(&s, "invalid version number in '-mmacosx-version-min=bogus'"),
      "a malformed option that decides is an error");

  s = noSources();
  s.minVersionOption = "-mmacos-version-min=9.0";
  TEST_ASSERT(
      failsWith(&s, "invalid version number in '-mmacos-version-min=9.0'"),
      "the error names the option as written");

  s = noSources();
  s.minVersionOption = "-mmacosx-version-min=";
  TEST_ASSERT(
      failsWith(&s, "missing version number in '-mmacosx-version-min='"),
      "an empty option that decides is an error");

  s = noSources();
  s.minVersionOption = "-mmacos-version-min=";
  TEST_ASSERT(
      failsWith(&s, "missing version number in '-mmacos-version-min='"),
      "the error for an empty option names it as written");

  s = noSources();
  s.environment = "bogus";
  TEST_ASSERT(
      failsWith(&s, "invalid version number in 'MACOSX_DEPLOYMENT_TARGET=bogus'"),
      "a malformed variable that decides is an error");

  s = noSources();
  s.environment = "bogus";
  addSdk15_4(&s);
  TEST_ASSERT(
      failsWith(&s, "invalid version number in 'MACOSX_DEPLOYMENT_TARGET=bogus'"),
      "a malformed variable that decides is an error also with the SDK's default");
}

/// An option whose version equals the one in the target name gets no warning; one that differs
/// does.
static void testOptionAgreeingWithName(void) {
  DeploymentTargetSources s = noSources();
  addName14(&s);
  s.minVersionOption = "-mmacosx-version-min=14";
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_NAME, 14, 0, 0, ""),
      "an option equal to the name's version is silent");

  s = noSources();
  addName14(&s);
  s.minVersionOption = "-mmacos-version-min=14.0.0";
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_NAME, 14, 0, 0, ""),
      "an option equal to the name's version in three numbers");

  s = noSources();
  addName14(&s);
  s.minVersionOption = "-mmacosx-version-min=14.1";
  TEST_ASSERT(
      resolvesTo(
          &s,
          DEPLOYMENT_TARGET_FROM_NAME,
          14,
          0,
          0,
          "overriding '-mmacosx-version-min=14.1' option with '--target=arm64-apple-macos14'"),
      "an option that differs from the name's version in the second number gets the warning");

  s = noSources();
  addName14(&s);
  s.minVersionOption = "-mmacosx-version-min=14.0.1";
  TEST_ASSERT(
      resolvesTo(
          &s,
          DEPLOYMENT_TARGET_FROM_NAME,
          14,
          0,
          0,
          "overriding '-mmacosx-version-min=14.0.1' option with '--target=arm64-apple-macos14'"),
      "an option that differs from the name's version in the third number gets the warning");
}

/// A malformed source after the one that decides is not looked at; an empty variable is as if
/// it were not set.
static void testLaterSourcesIgnored(void) {
  DeploymentTargetSources s = noSources();
  addName14(&s);
  s.environment = "bogus";
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_NAME, 14, 0, 0, ""),
      "a malformed variable after the name is ignored");

  s = noSources();
  s.minVersionOption = "-mmacosx-version-min=12";
  s.environment = "bogus";
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_OPTION, 12, 0, 0, ""),
      "a malformed variable after the option is ignored");

  s = noSources();
  s.environment = "";
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_DEFAULT, 11, 0, 0, ""),
      "an empty variable is as if it were not set");

  s = noSources();
  s.environment = "";
  addSdk15_4(&s);
  TEST_ASSERT(
      resolvesTo(&s, DEPLOYMENT_TARGET_FROM_SDK, 15, 4, 0, ""),
      "after an empty variable the SDK's default decides");
}

/// \param option The option as written.
/// \param expected The expected warning.
/// \return true if DeploymentTarget_describeUnused() writes \p expected.
static bool unusedIs(const char *option, const char *expected) {
  StringBuffer warning;
  StringBuffer_init(&warning);
  DeploymentTarget_describeUnused(option, &warning);
  bool ok = bufferIs(&warning, expected);
  StringBuffer_done(&warning);
  return ok;
}

/// The warning for the option given for a target that is not macOS, or for no target.
static void testDescribeUnused(void) {
  TEST_ASSERT(
      unusedIs(
          "-mmacosx-version-min=12.3",
          "argument unused during compilation: '-mmacosx-version-min=12.3'"),
      "the warning names the option as written");
  TEST_ASSERT(
      unusedIs(
          "-mmacos-version-min=", "argument unused during compilation: '-mmacos-version-min='"),
      "the warning names the other spelling as written");
}

int test_deployment_target_main(void) {
  printf("Testing DeploymentTarget...\n");

  testEachSourceAlone();
  testPairsInOrder();
  testMessages();
  testOptionAgreeingWithName();
  testLaterSourcesIgnored();
  testDescribeUnused();

  TEST_PASS();
  return 0;
}
