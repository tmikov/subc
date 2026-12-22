// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=arm64-apple-macos; o --target=x86_64-apple-macos -pedantic; o --target=x86_64-linux-gnu; o --target=aarch64-linux-gnu; echo END; } | %filecheck %s

// Apple's block pointer declarators, as Clang 18 takes them: accepted on the macOS targets, where
// Blocks are on by default, in every position a `*` may take, with the qualifiers after the `^`;
// pointer-sized and pointer-aligned; compatible as their function types are. On Linux each `^`
// is Clang's error and the type is made all the same. `__BLOCKS__` and `__block` are not
// defined, where Clang defines both on the macOS targets: subc declares blocks but does not
// compile them. A block literal is not supported, with a text of subc's own (on Linux, the same
// error as a declarator's `^`).
// clang-format off
#ifdef __BLOCKS__
#error "__BLOCKS__ is not defined"
#endif
#ifdef __block
#error "__block is not defined"
#endif
typedef void (^blk_t)(int);
void (^g1)(int);
int (^const g2)(void);
int (^volatile g3)(void);
void take(void (^)(int), int (^[3])(void));
void (^(^nested)(int))(double);
int (*(^bfp)(void))(int);
int (^*pb)(void);
int (^arr[4])(void);
int (^ (paren))(void);
typedef int F(void);
F ^fblk;
int (^__attribute__((aligned(16))) b3)(void);
struct S { int (^m)(int); char c; };
_Static_assert(sizeof(blk_t) == sizeof(void *) && _Alignof(blk_t) == _Alignof(void *), "");
_Static_assert(sizeof(struct S) == 2 * sizeof(void *), "");
_Static_assert(sizeof(int (^[4])(void)) == 4 * sizeof(void *), "");
_Static_assert(sizeof(int (^const *)(int)) == sizeof(void *), "");

// The SDK's block typedefs: EndpointSecurity/ESClient.h and AppleEXR.h.
typedef struct es_client_s es_client_t;
typedef struct es_message_s es_message_t;
typedef void (^es_handler_block_t)(es_client_t *, const es_message_t *);
int es_new_client(es_client_t **client, es_handler_block_t handler);
typedef void (^axr_data_destructor_t)(void *fileData, unsigned long fileSize);
void *axr_data_create(const void *fileBytes, unsigned long fileSize,
                      axr_data_destructor_t dataDestructor);

// Redeclarations: compatible function types, the composite.
void (^r1)(int);
void (^r1)(const int);
void (^r2)();
void (^r2)(int);
void (^ff2(void))(int);
blk_t ff2(void);
void (^r3)(int);
int (^r3)(int);
void (^r4)(int);
void (*r4)(int);

// `noreturn` goes to the function type under a block pointer, as under a pointer, silently.
void (^nr)(void) __attribute__((noreturn));
typedef void (^NR)(void) __attribute__((noreturn));
void (^nr2[2])(void) __attribute__((noreturn));
void (^*nr3)(void) __attribute__((noreturn));
void (^ __attribute__((noreturn)) nr4)(void);
_Static_assert(sizeof(void (^ __attribute__((noreturn)))(void)) == sizeof(void *), "");
int (^*nr5)[2] __attribute__((noreturn));

// What Clang rejects.
int (^restrict e1)(void);
int ^e2;
int (^e3)[3];
int (^e4(void))[2];
int (^e5)(void)(int);
int (^*(^e6)(void))[3];
_Static_assert(sizeof(int (^)[3]), "");
int e2, e3;

// Without a prototype: Clang's -Wstrict-prototypes with -pedantic, `block` where a `^` is
// written between the function derivation and the previous one.
int (^kr)();
void (*(^kr2)())();

// Casts: a block pointer to and from any pointer and integer, silently; not to or from a
// floating type. A block pointer is a scalar, of the type `_Generic` sees.
void (*fp)(int);
_Static_assert(sizeof((long)g1) == 8 && sizeof((blk_t)(void *)0) == 8 && sizeof(!g1) == 4, "");
_Static_assert(sizeof((blk_t)fp) == 8 && sizeof((int *)g1) == 8 && sizeof((blk_t)1) == 8, "");
_Static_assert(sizeof(g1 && 1) == 4, "");
_Static_assert(_Generic(g1, blk_t: 1, default: 0), "");
int c1 = sizeof((double)g1);
int c2 = sizeof((blk_t)1.0);

// A block literal.
_Static_assert(sizeof(^{ return 1; }) == 8, "");
int a[sizeof(^int (int x){ return x; }(1))];
int b[sizeof(^void (^(void))(int){ return 0; })];
int c[sizeof(^(int x) { return x; })];
enum { E1 = ^ };
enum { E2 = ^ int };
enum { E3 = ^(int x) 3 };
enum { E4 = (^ ) };

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:53:7: error: redefinition of 'r3' with a different type: 'int (^)(int)' vs 'void (^)(int)'
// CHECK-NEXT: {{.*}}.c:52:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:8: error: redefinition of 'r4' with a different type: 'void (*)(int)' vs 'void (^)(int)'
// CHECK-NEXT: {{.*}}.c:54:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:64:8: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:64:31: warning: 'noreturn' only applies to function types; type here is 'int *'
// CHECK-NEXT: {{.*}}.c:67:6: error: restrict requires a pointer or reference ('int (^)(void)' is invalid)
// CHECK-NEXT: {{.*}}.c:68:6: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:69:7: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:70:7: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:71:10: error: function cannot return function type 'int (int)'
// CHECK-NEXT: {{.*}}.c:72:10: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:73:29: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:88:25: error: pointer cannot be cast to type 'double'
// CHECK-NEXT: {{.*}}.c:89:24: error: operand of type 'double' cannot be cast to a pointer type
// CHECK-NEXT: {{.*}}.c:92:23: error: block literals are not supported
// CHECK-NEXT: {{.*}}.c:93:14: error: block literals are not supported
// CHECK-NEXT: {{.*}}.c:94:14: error: block literals are not supported
// CHECK-NEXT: {{.*}}.c:95:14: error: block literals are not supported
// CHECK-NEXT: {{.*}}.c:96:15: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:96:15: error: expected expression
// CHECK-NEXT: {{.*}}.c:97:19: error: expected expression
// CHECK-NEXT: {{.*}}.c:98:22: error: expected expression
// CHECK-NEXT: {{.*}}.c:99:16: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:99:16: error: expected expression
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:48:11: warning: a block declaration without a prototype is deprecated{{ $}}
// CHECK-NEXT: {{.*}}.c:53:7: error: redefinition of 'r3' with a different type: 'int (^)(int)' vs 'void (^)(int)'
// CHECK-NEXT: {{.*}}.c:52:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:8: error: redefinition of 'r4' with a different type: 'void (*)(int)' vs 'void (^)(int)'
// CHECK-NEXT: {{.*}}.c:54:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:64:8: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:64:31: warning: 'noreturn' only applies to function types; type here is 'int *'
// CHECK-NEXT: {{.*}}.c:67:6: error: restrict requires a pointer or reference ('int (^)(void)' is invalid)
// CHECK-NEXT: {{.*}}.c:68:6: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:69:7: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:70:7: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:71:10: error: function cannot return function type 'int (int)'
// CHECK-NEXT: {{.*}}.c:72:10: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:73:29: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:78:10: warning: a block declaration without a prototype is deprecated{{ $}}
// CHECK-NEXT: {{.*}}.c:79:14: warning: a block declaration without a prototype is deprecated{{ $}}
// CHECK-NEXT: {{.*}}.c:79:17: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:88:25: error: pointer cannot be cast to type 'double'
// CHECK-NEXT: {{.*}}.c:89:24: error: operand of type 'double' cannot be cast to a pointer type
// CHECK-NEXT: {{.*}}.c:92:23: error: block literals are not supported
// CHECK-NEXT: {{.*}}.c:93:14: error: block literals are not supported
// CHECK-NEXT: {{.*}}.c:94:14: error: block literals are not supported
// CHECK-NEXT: {{.*}}.c:95:14: error: block literals are not supported
// CHECK-NEXT: {{.*}}.c:96:15: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:96:15: error: expected expression
// CHECK-NEXT: {{.*}}.c:97:19: error: expected expression
// CHECK-NEXT: {{.*}}.c:98:22: error: expected expression
// CHECK-NEXT: {{.*}}.c:99:16: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:99:16: error: expected expression
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:17:15: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:18:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:19:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:20:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:21:17: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:21:31: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:22:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:22:9: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:23:8: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:24:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:25:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:26:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:28:3: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:29:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:30:17: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:33:28: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:34:28: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:39:15: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:41:15: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:46:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:47:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:48:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:49:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:50:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:52:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:53:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:53:7: error: redefinition of 'r3' with a different type: 'int (^)(int)' vs 'void (^)(int)'
// CHECK-NEXT: {{.*}}.c:52:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:54:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:55:8: error: redefinition of 'r4' with a different type: 'void (*)(int)' vs 'void (^)(int)'
// CHECK-NEXT: {{.*}}.c:54:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:58:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:59:15: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:60:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:61:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:62:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:63:29: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:64:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:64:8: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:64:31: warning: 'noreturn' only applies to function types; type here is 'int *'
// CHECK-NEXT: {{.*}}.c:67:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:67:6: error: restrict requires a pointer or reference ('int (^)(void)' is invalid)
// CHECK-NEXT: {{.*}}.c:68:5: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:68:6: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:69:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:69:7: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:70:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:70:7: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:71:10: error: function cannot return function type 'int (int)'
// CHECK-NEXT: {{.*}}.c:71:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:72:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:72:10: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:72:9: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:73:28: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:73:29: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:78:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:79:9: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:88:25: error: pointer cannot be cast to type 'double'
// CHECK-NEXT: {{.*}}.c:89:24: error: operand of type 'double' cannot be cast to a pointer type
// CHECK-NEXT: {{.*}}.c:92:23: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:93:14: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:94:21: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:94:14: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:95:14: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:96:15: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:96:15: error: expected expression
// CHECK-NEXT: {{.*}}.c:97:19: error: expected expression
// CHECK-NEXT: {{.*}}.c:98:22: error: expected expression
// CHECK-NEXT: {{.*}}.c:99:16: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:99:16: error: expected expression
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:17:15: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:18:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:19:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:20:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:21:17: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:21:31: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:22:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:22:9: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:23:8: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:24:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:25:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:26:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:28:3: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:29:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:30:17: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:33:28: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:34:28: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:39:15: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:41:15: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:46:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:47:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:48:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:49:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:50:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:52:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:53:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:53:7: error: redefinition of 'r3' with a different type: 'int (^)(int)' vs 'void (^)(int)'
// CHECK-NEXT: {{.*}}.c:52:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:54:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:55:8: error: redefinition of 'r4' with a different type: 'void (*)(int)' vs 'void (^)(int)'
// CHECK-NEXT: {{.*}}.c:54:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:58:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:59:15: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:60:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:61:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:62:7: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:63:29: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:64:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:64:8: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:64:31: warning: 'noreturn' only applies to function types; type here is 'int *'
// CHECK-NEXT: {{.*}}.c:67:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:67:6: error: restrict requires a pointer or reference ('int (^)(void)' is invalid)
// CHECK-NEXT: {{.*}}.c:68:5: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:68:6: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:69:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:69:7: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:70:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:70:7: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:71:10: error: function cannot return function type 'int (int)'
// CHECK-NEXT: {{.*}}.c:71:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:72:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:72:10: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:72:9: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:73:28: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:73:29: error: block pointer to non-function type is invalid
// CHECK-NEXT: {{.*}}.c:78:6: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:79:9: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:88:25: error: pointer cannot be cast to type 'double'
// CHECK-NEXT: {{.*}}.c:89:24: error: operand of type 'double' cannot be cast to a pointer type
// CHECK-NEXT: {{.*}}.c:92:23: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:93:14: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:94:21: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:94:14: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:95:14: error: blocks support disabled - compile with -fblocks or pick a deployment target that supports them
// CHECK-NEXT: {{.*}}.c:96:15: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:96:15: error: expected expression
// CHECK-NEXT: {{.*}}.c:97:19: error: expected expression
// CHECK-NEXT: {{.*}}.c:98:22: error: expected expression
// CHECK-NEXT: {{.*}}.c:99:16: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:99:16: error: expected expression
// CHECK-NEXT: {{^}}END{{$}}
