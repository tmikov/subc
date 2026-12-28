#ifndef COMPILER_SUPPORT_H
#define COMPILER_SUPPORT_H

/// \file CompilerSupport.h
/// Compiler-specific extensions and attributes, and small language helpers.
///
/// This header provides portable macros for common compiler-specific
/// features like branch prediction hints, function inlining control,
/// and format string checking. The macros gracefully degrade to no-ops
/// on compilers that don't support these features. It also provides
/// COUNT_OF(), which needs no compiler support.
///
/// There is no macro for non-returning functions: use the C11 keyword _Noreturn.

// Branch prediction hints

/// Provides a hint to the compiler that the expression is likely to be true.
/// This can help optimize hot paths by improving branch prediction.
///
/// Usage: if (LIKELY(ptr != NULL)) { ... }
///
/// \param expr The scalar expression expected to be nonzero
/// \return 1 if expr is nonzero, otherwise 0 (an int)
#if defined(__GNUC__) || defined(__clang__)
#define LIKELY(expr) ((int)__builtin_expect(!!(expr), 1))
#else
#define LIKELY(expr) (!!(expr))
#endif

/// Provides a hint to the compiler that the expression is likely to be false.
/// This can help optimize error paths by improving branch prediction.
///
/// Usage: if (UNLIKELY(error != 0)) { ... }
///
/// \param expr The scalar expression expected to be zero
/// \return 1 if expr is nonzero, otherwise 0 (an int)
#if defined(__GNUC__) || defined(__clang__)
#define UNLIKELY(expr) ((int)__builtin_expect(!!(expr), 0))
#else
#define UNLIKELY(expr) (!!(expr))
#endif

// Function inlining control

/// Declares a function static inline and forces it to be inlined whenever possible.
/// Use sparingly, as the compiler usually makes good inlining decisions.
///
/// It includes static because in C a plain inline definition is not an external definition: a
/// call that is not inlined (or taking the function's address) would fail to link unless some
/// file also provides an extern definition.
///
/// Usage: COMPILER_ALWAYS_INLINE int fastFunction(int x) { return x * 2; }
#if defined(__GNUC__) || defined(__clang__)
#define COMPILER_ALWAYS_INLINE static inline __attribute__((always_inline))
#elif defined(_MSC_VER)
#define COMPILER_ALWAYS_INLINE static __forceinline
#else
#define COMPILER_ALWAYS_INLINE static inline
#endif

/// Prevents a function from being inlined.
/// Useful for rarely-used functions to reduce code size.
///
/// Usage: COMPILER_NEVER_INLINE void errorHandler(const char *msg) { ... }
#if defined(__GNUC__) || defined(__clang__)
#define COMPILER_NEVER_INLINE __attribute__((noinline))
#elif defined(_MSC_VER)
#define COMPILER_NEVER_INLINE __declspec(noinline)
#else
#define COMPILER_NEVER_INLINE
#endif

// Format string checking

/// Enables compile-time format string checking for printf-like functions.
/// Parameter indexes are 1-based: 1 is the first parameter of the function.
/// For functions taking a va_list instead of "...", pass 0 as args_index.
///
/// Usage: void logError(const char *format, ...) COMPILER_FORMAT(1, 2);
///
/// \param format_index The 1-based index of the format string parameter
/// \param args_index The 1-based index of the first variadic argument
#if defined(__GNUC__) || defined(__clang__)
#define COMPILER_FORMAT(format_index, args_index) \
  __attribute__((format(printf, format_index, args_index)))
#else
#define COMPILER_FORMAT(format_index, args_index)
#endif

// Additional useful attributes

/// Marks a function as pure: it has no side effects, and its result depends only on its
/// arguments and on memory it reads (through pointer arguments or globals).
/// Allows the compiler to merge repeated calls with the same arguments when no memory is
/// written in between.
///
/// Usage: COMPILER_PURE int calculateHash(const char *str);
#if defined(__GNUC__) || defined(__clang__)
#define COMPILER_PURE __attribute__((pure))
#else
#define COMPILER_PURE
#endif

/// Marks a function as const: it has no side effects, and its result depends only on the
/// values of its arguments. Stronger than COMPILER_PURE: the function must not read any memory
/// that can change between calls, including through pointer arguments and globals.
///
/// Usage: COMPILER_CONST int addNumbers(int a, int b);
#if defined(__GNUC__) || defined(__clang__)
#define COMPILER_CONST __attribute__((const))
#else
#define COMPILER_CONST
#endif

/// Marks a function as malloc-like: the returned pointer does not alias any
/// other pointer valid when the function returns.
///
/// Usage: void *allocateBlock(size_t size) COMPILER_MALLOC;
#if defined(__GNUC__) || defined(__clang__)
#define COMPILER_MALLOC __attribute__((malloc))
#else
#define COMPILER_MALLOC
#endif

// Sanitizers

/// 1 in a build with AddressSanitizer, which finds the uses of freed memory; 0 in any other.
///
/// Usage: if (COMPILER_ADDRESS_SANITIZER) { ... }
#if defined(__SANITIZE_ADDRESS__)
#define COMPILER_ADDRESS_SANITIZER 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define COMPILER_ADDRESS_SANITIZER 1
#endif
#endif
#ifndef COMPILER_ADDRESS_SANITIZER
#define COMPILER_ADDRESS_SANITIZER 0
#endif

// Language helpers

/// The number of elements of array \p x. \p x must be an array, not a pointer.
#define COUNT_OF(x) (sizeof(x) / sizeof((x)[0]))

#endif // COMPILER_SUPPORT_H
