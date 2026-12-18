#ifndef LIKE_SDK_H
#define LIKE_SDK_H
#if !defined(__GNUC__) || __GNUC__ < 4
#error unsupported compiler
#endif
#if defined(__has_feature) && __has_feature(modules)
int uses_modules;
#endif
#if __has_attribute(swift_name)
int has_swift_name;
#endif
#ifndef MIN_REQUIRED
#if defined(__has_builtin)
#if __has_builtin(__is_target_os)
#define MIN_REQUIRED 1
#elif __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
#define MIN_REQUIRED __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__
#endif
#endif
#endif
#ifndef __has_attribute
#define __has_attribute(x) 0
#endif
#if __has_include(<sdk.h>)
#import <sdk.h>
#endif
#import <sdk.h>
#pragma mark - Don't stop here
#if !defined(__has_extension) || !__has_extension(define_target_os_macros)
#if __APPLE__ && __MACH__
#define TARGET_OS_MAC 1
#endif
#endif
#if __has_attribute(availability)
int has_availability;
#endif
int min_required = MIN_REQUIRED, os_mac = TARGET_OS_MAC;
#endif
