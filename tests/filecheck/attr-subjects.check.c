// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; echo END; } | %filecheck %s

// What each attribute can be on and the arguments it takes, with Clang 18's diagnostics, those of
// attributes that have no effect in subc too: at file scope and in blocks, on objects of each
// storage duration, functions with and without a prototype, inline or not, pointers to functions,
// typedef names, parameters, members, bit-fields, tags, enumeration constants and labels; an
// identifier or a string literal where one is wanted, and expressions elsewhere, whose errors are
// Clang's; the attributes of function types; the calling conventions a target does not have.
// clang-format off
int i;
int a1 __attribute__((cold, hot, noinline, naked, target("sse2"), constructor));
static int a2 __attribute__((common, uninitialized, retain));
extern _Thread_local int a3 __attribute__((tls_model("initial-exec"), acquired_after));
int (*a4)(int) __attribute__((format(printf, 1), nothrow, cold));
int (*a5)() __attribute__((format(printf, 1, 2), nothrow));
int b1() __attribute__((format(printf, 1, 2), cold, artificial));
inline int b2(int) __attribute__((artificial, unknown_one, malloc(1)));
int b3(int)
  __attribute__((flag_enum, warn_unused, tls_model("local-exec"), lockable, counted_by(i)));
int b4(int) __attribute__((fallthrough, musttail));
typedef int c1 __attribute__((cold, overloadable, noescape, alias("i"), alloc_size(1)));
void c2(int p __attribute__((cold, section("x"), cleanup(c2), weak, used, format(printf, 1, 2))));
struct c3 {
  int m __attribute__((guarded_var, cold, weak, section("x"), mode(SI)));
  int n : 3 __attribute__((noinline, alias("x")));
  int (*f)(int) __attribute__((nothrow, hot));
};
struct __attribute__((flag_enum, cold, weak, section("x"), warn_unused, alias("x"))) c4 { int a; };
union __attribute__((abi_tag("x"), warn_unused_result, no_randomize_layout)) c5 { int a; }
  __attribute__((hot));
enum __attribute__((flag_enum, warn_unused, enum_extensibility(open))) c6 {
  E1 __attribute__((cold, deprecated)) };

int d1 __attribute__((common(1), unused(1), nocommon(1, 2)));
int d2(char *) __attribute__((format(printf, 1), format, format_arg, alloc_size(1, 2, 3)));
int d3(int) __attribute__((assume_aligned, patchable_function_entry, alloc_size));
int d4(void) __attribute__((constructor(1, 2), assume_aligned(1, 2, 3)));
int e1(int) __attribute__((section(1), alias(i), weakref(2)));
int e2(int) __attribute__((section(("text")), annotate(i, 1)));
int e3(int) __attribute__((annotate("x", 1), annotate("x", 1 +, 2), cold));
int e4(int) __attribute__((constructor(zz)));
int e5 __attribute__((unknown_one(zz), unknown_one(zz, 1), unknown_one(zz + 1), device(zz)));
int e6 __attribute__((unknown_one(1, "x", i), unknown_one(1 2)));

int f1 __attribute__((cdecl, noreturn));
int (*f2)(int) __attribute__((cdecl, fastcall, amdgpu_kernel));
void f3(void) __attribute__((stdcall, pcs("aapcs"), swiftcall(1)));
void f5(void) __attribute__((regcall));
void f6(void) __attribute__((aarch64_vector_pcs));
struct __attribute__((cdecl, noreturn)) f4;

void g(void) {
  int x __attribute__((cold, uninitialized, mode(SI)));
  static int y __attribute__((uninitialized, common, retain));
  int h(int) __attribute__((cold, warn_unused, format_arg));
  typedef int T __attribute__((cold, section("x")));
  extern int z __attribute__((cold));
  struct __attribute__((cold)) S { int a __attribute__((hot)); } s;
  L: __attribute__((cold, unused, hot(1), fallthrough, aligned(8))) ;
  goto L;
}
// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:11:23: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:11:29: warning: 'hot' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:11:34: warning: 'noinline' attribute only applies to functions and statements
// CHECK-NEXT: {{.*}}.c:11:44: warning: 'naked' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:11:51: error: 'target' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:11:67: warning: 'constructor' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:12:38: warning: 'uninitialized' attribute only applies to local variables
// CHECK-NEXT: {{.*}}.c:13:71: warning: 'acquired_after' attribute only applies to non-static data members and global variables
// CHECK-NEXT: {{.*}}.c:14:31: error: 'format' attribute requires exactly 3 arguments
// CHECK-NEXT: {{.*}}.c:14:59: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:15:28: warning: 'format' attribute only applies to Objective-C methods, blocks, and non-K&R-style functions
// CHECK-NEXT: {{.*}}.c:16:25: warning: 'format' attribute only applies to Objective-C methods, blocks, and non-K&R-style functions
// CHECK-NEXT: {{.*}}.c:16:53: warning: 'artificial' attribute only applies to inline functions
// CHECK-NEXT: {{.*}}.c:17:47: warning: unknown attribute 'unknown_one' ignored
// CHECK-NEXT: {{.*}}.c:17:60: error: 'malloc' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:19:18: warning: 'flag_enum' attribute only applies to enums
// CHECK-NEXT: {{.*}}.c:19:29: warning: 'warn_unused' attribute only applies to structs, unions, and classes
// CHECK-NEXT: {{.*}}.c:19:42: error: 'tls_model' attribute only applies to thread-local variables
// CHECK-NEXT: {{.*}}.c:19:67: warning: 'lockable' attribute only applies to structs, unions, and classes
// CHECK-NEXT: {{.*}}.c:19:77: warning: 'counted_by' attribute only applies to non-static data members
// CHECK-NEXT: {{.*}}.c:20:28: error: 'fallthrough' attribute cannot be applied to a declaration
// CHECK-NEXT: {{.*}}.c:20:41: error: 'musttail' attribute cannot be applied to a declaration
// CHECK-NEXT: {{.*}}.c:21:31: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:21:37: error: 'overloadable' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:21:51: warning: 'noescape' attribute only applies to parameters
// CHECK-NEXT: {{.*}}.c:21:61: error: 'alias' attribute only applies to functions and global variables
// CHECK-NEXT: {{.*}}.c:21:73: warning: 'alloc_size' attribute only applies to non-K&R-style functions
// CHECK-NEXT: {{.*}}.c:22:58: error: use of undeclared identifier 'c2'
// CHECK-NEXT: {{.*}}.c:22:30: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:22:36: error: 'section' attribute only applies to functions, global variables, Objective-C methods, and Objective-C properties
// CHECK-NEXT: {{.*}}.c:22:69: warning: 'used' attribute only applies to variables with non-local storage, functions, and Objective-C methods
// CHECK-NEXT: {{.*}}.c:22:75: warning: 'format' attribute only applies to Objective-C methods, blocks, and non-K&R-style functions
// CHECK-NEXT: {{.*}}.c:24:37: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:24:43: warning: 'weak' attribute only applies to variables, functions, and classes
// CHECK-NEXT: {{.*}}.c:24:49: error: 'section' attribute only applies to functions, global variables, Objective-C methods, and Objective-C properties
// CHECK-NEXT: {{.*}}.c:25:28: warning: 'noinline' attribute only applies to functions and statements
// CHECK-NEXT: {{.*}}.c:25:38: error: 'alias' attribute only applies to functions and global variables
// CHECK-NEXT: {{.*}}.c:26:41: warning: 'hot' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:28:23: warning: 'flag_enum' attribute only applies to enums
// CHECK-NEXT: {{.*}}.c:28:34: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:28:40: warning: 'weak' attribute only applies to variables, functions, and classes
// CHECK-NEXT: {{.*}}.c:28:46: error: 'section' attribute only applies to functions, global variables, Objective-C methods, and Objective-C properties
// CHECK-NEXT: {{.*}}.c:28:73: error: 'alias' attribute only applies to functions and global variables
// CHECK-NEXT: {{.*}}.c:29:22: error: 'abi_tag' attribute only applies to structs, variables, functions, and namespaces
// CHECK-NEXT: {{.*}}.c:30:18: warning: 'hot' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:31:32: warning: 'warn_unused' attribute only applies to structs, unions, and classes
// CHECK-NEXT: {{.*}}.c:32:21: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:34:23: error: 'common' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:34:34: error: 'unused' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:34:45: error: 'nocommon' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:35:31: error: 'format' attribute requires exactly 3 arguments
// CHECK-NEXT: {{.*}}.c:35:50: error: 'format' attribute requires exactly 3 arguments
// CHECK-NEXT: {{.*}}.c:35:58: error: 'format_arg' attribute takes one argument
// CHECK-NEXT: {{.*}}.c:35:70: error: 'alloc_size' attribute takes no more than 2 arguments
// CHECK-NEXT: {{.*}}.c:36:28: error: 'assume_aligned' attribute takes at least 1 argument
// CHECK-NEXT: {{.*}}.c:36:44: error: 'patchable_function_entry' attribute takes at least 1 argument
// CHECK-NEXT: {{.*}}.c:36:70: error: 'alloc_size' attribute takes at least 1 argument
// CHECK-NEXT: {{.*}}.c:37:29: error: 'constructor' attribute takes no more than 1 argument
// CHECK-NEXT: {{.*}}.c:37:48: error: 'assume_aligned' attribute takes no more than 2 arguments
// CHECK-NEXT: {{.*}}.c:38:36: error: expected string literal as argument of 'section' attribute
// CHECK-NEXT: {{.*}}.c:38:46: error: expected string literal as argument of 'alias' attribute
// CHECK-NEXT: {{.*}}.c:38:58: error: expected string literal as argument of 'weakref' attribute
// CHECK-NEXT: {{.*}}.c:39:56: error: expected string literal as argument of 'annotate' attribute
// CHECK-NEXT: {{.*}}.c:40:63: error: expected expression
// CHECK-NEXT: {{.*}}.c:41:40: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:42:72: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:42:88: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:42:23: warning: unknown attribute 'unknown_one' ignored
// CHECK-NEXT: {{.*}}.c:42:40: warning: unknown attribute 'unknown_one' ignored
// CHECK-NEXT: {{.*}}.c:43:60: error: expected ')'
// CHECK-NEXT: {{.*}}.c:43:60: error: expected ')'
// CHECK-NEXT: {{.*}}.c:43:23: warning: unknown attribute 'unknown_one' ignored
// CHECK-NEXT: {{.*}}.c:43:64: error: extraneous ')' before ';'
// CHECK-NEXT: {{.*}}.c:45:23: warning: 'cdecl' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:45:30: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:46:38: warning: 'fastcall' calling convention is not supported for this target
// CHECK-NEXT: {{.*}}.c:46:48: warning: 'amdgpu_kernel' calling convention is not supported for this target
// CHECK-NEXT: {{.*}}.c:47:30: warning: 'stdcall' calling convention is not supported for this target
// CHECK-NEXT: {{.*}}.c:47:39: warning: 'pcs' calling convention is not supported for this target
// CHECK-NEXT: {{.*}}.c:47:53: error: 'swiftcall' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:49:30: warning: 'aarch64_vector_pcs' calling convention is not supported for this target
// CHECK-NEXT: {{.*}}.c:50:23: warning: 'cdecl' attribute only applies to functions and methods
// CHECK-NEXT: {{.*}}.c:50:30: warning: 'noreturn' attribute only applies to functions and methods
// CHECK-NEXT: {{.*}}.c:53:24: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:54:31: warning: 'uninitialized' attribute only applies to local variables
// CHECK-NEXT: {{.*}}.c:55:35: warning: 'warn_unused' attribute only applies to structs, unions, and classes
// CHECK-NEXT: {{.*}}.c:55:48: error: 'format_arg' attribute takes one argument
// CHECK-NEXT: {{.*}}.c:56:32: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:56:38: error: 'section' attribute only applies to functions, global variables, Objective-C methods, and Objective-C properties
// CHECK-NEXT: {{.*}}.c:57:31: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:58:25: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:58:57: warning: 'hot' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:59:21: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:59:35: warning: 'hot' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:59:43: error: 'fallthrough' attribute cannot be applied to a declaration
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:11:23: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:11:29: warning: 'hot' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:11:34: warning: 'noinline' attribute only applies to functions and statements
// CHECK-NEXT: {{.*}}.c:11:44: warning: 'naked' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:11:51: error: 'target' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:11:67: warning: 'constructor' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:12:38: warning: 'uninitialized' attribute only applies to local variables
// CHECK-NEXT: {{.*}}.c:13:71: warning: 'acquired_after' attribute only applies to non-static data members and global variables
// CHECK-NEXT: {{.*}}.c:14:31: error: 'format' attribute requires exactly 3 arguments
// CHECK-NEXT: {{.*}}.c:14:59: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:15:28: warning: 'format' attribute only applies to Objective-C methods, blocks, and non-K&R-style functions
// CHECK-NEXT: {{.*}}.c:16:25: warning: 'format' attribute only applies to Objective-C methods, blocks, and non-K&R-style functions
// CHECK-NEXT: {{.*}}.c:16:53: warning: 'artificial' attribute only applies to inline functions
// CHECK-NEXT: {{.*}}.c:17:47: warning: unknown attribute 'unknown_one' ignored
// CHECK-NEXT: {{.*}}.c:17:60: error: 'malloc' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:19:18: warning: 'flag_enum' attribute only applies to enums
// CHECK-NEXT: {{.*}}.c:19:29: warning: 'warn_unused' attribute only applies to structs, unions, and classes
// CHECK-NEXT: {{.*}}.c:19:42: error: 'tls_model' attribute only applies to thread-local variables
// CHECK-NEXT: {{.*}}.c:19:67: warning: 'lockable' attribute only applies to structs, unions, and classes
// CHECK-NEXT: {{.*}}.c:19:77: warning: 'counted_by' attribute only applies to non-static data members
// CHECK-NEXT: {{.*}}.c:20:28: error: 'fallthrough' attribute cannot be applied to a declaration
// CHECK-NEXT: {{.*}}.c:20:41: error: 'musttail' attribute cannot be applied to a declaration
// CHECK-NEXT: {{.*}}.c:21:31: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:21:37: error: 'overloadable' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:21:51: warning: 'noescape' attribute only applies to parameters
// CHECK-NEXT: {{.*}}.c:21:61: error: 'alias' attribute only applies to functions and global variables
// CHECK-NEXT: {{.*}}.c:21:73: warning: 'alloc_size' attribute only applies to non-K&R-style functions
// CHECK-NEXT: {{.*}}.c:22:58: error: use of undeclared identifier 'c2'
// CHECK-NEXT: {{.*}}.c:22:30: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:22:36: error: 'section' attribute only applies to functions, global variables, Objective-C methods, and Objective-C properties
// CHECK-NEXT: {{.*}}.c:22:69: warning: 'used' attribute only applies to variables with non-local storage, functions, and Objective-C methods
// CHECK-NEXT: {{.*}}.c:22:75: warning: 'format' attribute only applies to Objective-C methods, blocks, and non-K&R-style functions
// CHECK-NEXT: {{.*}}.c:24:37: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:24:43: warning: 'weak' attribute only applies to variables, functions, and classes
// CHECK-NEXT: {{.*}}.c:24:49: error: 'section' attribute only applies to functions, global variables, Objective-C methods, and Objective-C properties
// CHECK-NEXT: {{.*}}.c:25:28: warning: 'noinline' attribute only applies to functions and statements
// CHECK-NEXT: {{.*}}.c:25:38: error: 'alias' attribute only applies to functions and global variables
// CHECK-NEXT: {{.*}}.c:26:41: warning: 'hot' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:28:23: warning: 'flag_enum' attribute only applies to enums
// CHECK-NEXT: {{.*}}.c:28:34: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:28:40: warning: 'weak' attribute only applies to variables, functions, and classes
// CHECK-NEXT: {{.*}}.c:28:46: error: 'section' attribute only applies to functions, global variables, Objective-C methods, and Objective-C properties
// CHECK-NEXT: {{.*}}.c:28:73: error: 'alias' attribute only applies to functions and global variables
// CHECK-NEXT: {{.*}}.c:29:22: error: 'abi_tag' attribute only applies to structs, variables, functions, and namespaces
// CHECK-NEXT: {{.*}}.c:30:18: warning: 'hot' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:31:32: warning: 'warn_unused' attribute only applies to structs, unions, and classes
// CHECK-NEXT: {{.*}}.c:32:21: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:34:23: error: 'common' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:34:34: error: 'unused' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:34:45: error: 'nocommon' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:35:31: error: 'format' attribute requires exactly 3 arguments
// CHECK-NEXT: {{.*}}.c:35:50: error: 'format' attribute requires exactly 3 arguments
// CHECK-NEXT: {{.*}}.c:35:58: error: 'format_arg' attribute takes one argument
// CHECK-NEXT: {{.*}}.c:35:70: error: 'alloc_size' attribute takes no more than 2 arguments
// CHECK-NEXT: {{.*}}.c:36:28: error: 'assume_aligned' attribute takes at least 1 argument
// CHECK-NEXT: {{.*}}.c:36:44: error: 'patchable_function_entry' attribute takes at least 1 argument
// CHECK-NEXT: {{.*}}.c:36:70: error: 'alloc_size' attribute takes at least 1 argument
// CHECK-NEXT: {{.*}}.c:37:29: error: 'constructor' attribute takes no more than 1 argument
// CHECK-NEXT: {{.*}}.c:37:48: error: 'assume_aligned' attribute takes no more than 2 arguments
// CHECK-NEXT: {{.*}}.c:38:36: error: expected string literal as argument of 'section' attribute
// CHECK-NEXT: {{.*}}.c:38:46: error: expected string literal as argument of 'alias' attribute
// CHECK-NEXT: {{.*}}.c:38:58: error: expected string literal as argument of 'weakref' attribute
// CHECK-NEXT: {{.*}}.c:39:56: error: expected string literal as argument of 'annotate' attribute
// CHECK-NEXT: {{.*}}.c:40:63: error: expected expression
// CHECK-NEXT: {{.*}}.c:41:40: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:42:72: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:42:88: error: use of undeclared identifier 'zz'
// CHECK-NEXT: {{.*}}.c:42:23: warning: unknown attribute 'unknown_one' ignored
// CHECK-NEXT: {{.*}}.c:42:40: warning: unknown attribute 'unknown_one' ignored
// CHECK-NEXT: {{.*}}.c:43:60: error: expected ')'
// CHECK-NEXT: {{.*}}.c:43:60: error: expected ')'
// CHECK-NEXT: {{.*}}.c:43:23: warning: unknown attribute 'unknown_one' ignored
// CHECK-NEXT: {{.*}}.c:43:64: error: extraneous ')' before ';'
// CHECK-NEXT: {{.*}}.c:45:23: warning: 'cdecl' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:45:30: warning: 'noreturn' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:46:38: warning: 'fastcall' calling convention is not supported for this target
// CHECK-NEXT: {{.*}}.c:46:48: warning: 'amdgpu_kernel' calling convention is not supported for this target
// CHECK-NEXT: {{.*}}.c:47:30: warning: 'stdcall' calling convention is not supported for this target
// CHECK-NEXT: {{.*}}.c:47:39: warning: 'pcs' calling convention is not supported for this target
// CHECK-NEXT: {{.*}}.c:47:53: error: 'swiftcall' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:48:30: warning: 'regcall' calling convention is not supported for this target
// CHECK-NEXT: {{.*}}.c:50:23: warning: 'cdecl' attribute only applies to functions and methods
// CHECK-NEXT: {{.*}}.c:50:30: warning: 'noreturn' attribute only applies to functions and methods
// CHECK-NEXT: {{.*}}.c:53:24: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:54:31: warning: 'uninitialized' attribute only applies to local variables
// CHECK-NEXT: {{.*}}.c:55:35: warning: 'warn_unused' attribute only applies to structs, unions, and classes
// CHECK-NEXT: {{.*}}.c:55:48: error: 'format_arg' attribute takes one argument
// CHECK-NEXT: {{.*}}.c:56:32: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:56:38: error: 'section' attribute only applies to functions, global variables, Objective-C methods, and Objective-C properties
// CHECK-NEXT: {{.*}}.c:57:31: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:58:25: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:58:57: warning: 'hot' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:59:21: warning: 'cold' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:59:35: warning: 'hot' attribute only applies to functions
// CHECK-NEXT: {{.*}}.c:59:43: error: 'fallthrough' attribute cannot be applied to a declaration
// CHECK-NEXT: {{^}}END{{$}}
