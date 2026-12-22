// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu -pedantic; o --target=aarch64-linux-gnu; o --target=arm64-apple-macos; o --target=x86_64-apple-macos; echo END; } | %filecheck %s

// _Float16, as Clang 18 takes it on the four targets: a keyword and a type specifier, alone or
// with _Complex, binary16 of size and alignment 2, no -pedantic diagnostic; ranked below float
// in the usual arithmetic conversions; its literals (f16, F16) rounded once to binary16, each
// operation too; math.h's and tgmath.h's declarations.
// clang-format off
_Float16 h;
_Complex _Float16 ch;
_Float16 _Complex ch2;
_Static_assert(sizeof(_Float16) == 2 && _Alignof(_Float16) == 2, "");
_Static_assert(sizeof(_Complex _Float16) == 4 && _Alignof(_Complex _Float16) == 2, "");
struct S { char c; _Float16 h; char d; };
_Static_assert(sizeof(struct S) == 6, "");
_Static_assert(sizeof(_Float16 [3]) == 6, "");
long _Float16 e1;
short _Float16 e2;
unsigned _Float16 e3;
_Float16 float e4;
int _Float16 e5;
_Imaginary _Float16 e6;
int _Float16;
void m();
void m(_Float16);

// The type of a literal, and the usual arithmetic conversions.
_Static_assert(sizeof(1.0f16) == 2 && sizeof(1.0F16) == 2 && sizeof(0x1p-3f16) == 2, "");
_Static_assert(_Generic(1.0f16, _Float16: 1, default: 0), "");
_Static_assert(_Generic(1.0f16 + 1, _Float16: 1, default: 0), "");
_Static_assert(_Generic(1.0f16 + 1.0f, float: 1, default: 0), "");
_Static_assert(sizeof(1.0f16 + 1) == 2 && sizeof(1.0f16 * 2LL) == 2, "");
_Static_assert(sizeof(1.0f16 + 1.0f) == 4 && sizeof(1.0f16 + 1.0) == 8, "");
_Static_assert(sizeof(-1.0f16) == 2 && sizeof(1 ? 1.0f16 : 1.0f) == 4, "");

// Folding: each operation rounded once to binary16, halfway cases to even.
_Static_assert(1.0f16 + 0x1p-11f16 == 1.0f16, "a tie, down");
_Static_assert(0x1.004p0f16 + 0x1p-11f16 == 0x1.008p0f16, "a tie, up");
_Static_assert(1.0f16 / 3.0f16 == 0x1.554p-2f16, "");
_Static_assert(0x1.ffcp15f16 + 16.0f16 > 0x1.ffcp15f16, "65520 is infinite");
_Static_assert(0x1.ffcp15f16 + 15.0f16 == 0x1.ffcp15f16, "65519 is not");
_Static_assert(0x1p-24f16 * 0.5f16 == 0.0f16 && 0x1p-24f16 * 2.5f16 == 0x1p-23f16, "");
_Static_assert(1.00048828125000001f16 == 0x1.004p0f16, "a decimal literal rounded once");
_Static_assert(1.00048828125f16 == 1.0f16, "on the midpoint, to even");
_Static_assert(0.1f16 == 0x1.998p-4f16, "");
_Static_assert(1e5f16 > 0, "");
_Static_assert(1e-10f16 == 0, "");
_Static_assert(1.5F16 == 2, "");
_Static_assert(0.1f16 + 0.2f16 == 1, "");
int a[(int)1e5f16];

// math.h (the SDK's, macOS 15) and tgmath.h.
extern _Float16 __fabsf16(_Float16);
extern _Float16 __hypotf16(_Float16, _Float16);
extern _Float16 __fmaf16(_Float16, _Float16, _Float16);
static _Float16 __attribute__((__overloadable__)) __tg_promote(_Float16);
static float __attribute__((__overloadable__)) __tg_promote(float);
static _Float16 __attribute__((__overloadable__, __always_inline__)) __tg_fabs(_Float16 __x)
    {return __fabsf16(__x);}

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:16:1: error: 'long _Float16' is invalid
// CHECK-NEXT: {{.*}}.c:17:1: error: 'short _Float16' is invalid
// CHECK-NEXT: {{.*}}.c:18:1: error: '_Float16' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:19:10: error: cannot combine with previous '_Float16' declaration specifier
// CHECK-NEXT: {{.*}}.c:20:5: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:21:1: error: imaginary types are not supported
// CHECK-NEXT: {{.*}}.c:22:5: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:22:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:23:7: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:23:6: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:24:6: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:36:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:37:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:38:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:39:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:40:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:41:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:42:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:43:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:44:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:45:16: warning: magnitude of floating-point constant too large for type '_Float16'; maximum is 65504
// CHECK-NEXT: {{.*}}.c:45:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:46:16: warning: magnitude of floating-point constant too small for type '_Float16'; minimum is 5.9605E-8
// CHECK-NEXT: {{.*}}.c:46:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:47:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:47:16: error: static assertion failed due to requirement '1.5F16 == 2':{{ $}}
// CHECK-NEXT: {{.*}}.c:48:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:48:16: error: static assertion failed due to requirement '0.099976F16 + 0.19995F16 == 1':{{ $}}
// CHECK-NEXT: {{.*}}.c:48:32: note: expression evaluates to '0.2998 == 1'
// CHECK-NEXT: {{.*}}.c:49:12: warning: magnitude of floating-point constant too large for type '_Float16'; maximum is 65504
// CHECK-NEXT: {{.*}}.c:49:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{^}}== --target=aarch64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:16:1: error: 'long _Float16' is invalid
// CHECK-NEXT: {{.*}}.c:17:1: error: 'short _Float16' is invalid
// CHECK-NEXT: {{.*}}.c:18:1: error: '_Float16' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:19:10: error: cannot combine with previous '_Float16' declaration specifier
// CHECK-NEXT: {{.*}}.c:20:5: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:21:1: error: imaginary types are not supported
// CHECK-NEXT: {{.*}}.c:22:5: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:22:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:23:6: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:24:6: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:45:16: warning: magnitude of floating-point constant too large for type '_Float16'; maximum is 65504
// CHECK-NEXT: {{.*}}.c:46:16: warning: magnitude of floating-point constant too small for type '_Float16'; minimum is 5.9605E-8
// CHECK-NEXT: {{.*}}.c:47:16: error: static assertion failed due to requirement '1.5F16 == 2':{{ $}}
// CHECK-NEXT: {{.*}}.c:48:16: error: static assertion failed due to requirement '0.099976F16 + 0.19995F16 == 1':{{ $}}
// CHECK-NEXT: {{.*}}.c:48:32: note: expression evaluates to '0.2998 == 1'
// CHECK-NEXT: {{.*}}.c:49:12: warning: magnitude of floating-point constant too large for type '_Float16'; maximum is 65504
// CHECK-NEXT: {{.*}}.c:49:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:16:1: error: 'long _Float16' is invalid
// CHECK-NEXT: {{.*}}.c:17:1: error: 'short _Float16' is invalid
// CHECK-NEXT: {{.*}}.c:18:1: error: '_Float16' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:19:10: error: cannot combine with previous '_Float16' declaration specifier
// CHECK-NEXT: {{.*}}.c:20:5: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:21:1: error: imaginary types are not supported
// CHECK-NEXT: {{.*}}.c:22:5: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:22:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:23:6: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:24:6: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:45:16: warning: magnitude of floating-point constant too large for type '_Float16'; maximum is 65504
// CHECK-NEXT: {{.*}}.c:46:16: warning: magnitude of floating-point constant too small for type '_Float16'; minimum is 5.9605E-8
// CHECK-NEXT: {{.*}}.c:47:16: error: static assertion failed due to requirement '1.5F16 == 2':{{ $}}
// CHECK-NEXT: {{.*}}.c:48:16: error: static assertion failed due to requirement '0.099976F16 + 0.19995F16 == 1':{{ $}}
// CHECK-NEXT: {{.*}}.c:48:32: note: expression evaluates to '0.2998 == 1'
// CHECK-NEXT: {{.*}}.c:49:12: warning: magnitude of floating-point constant too large for type '_Float16'; maximum is 65504
// CHECK-NEXT: {{.*}}.c:49:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{^}}== --target=x86_64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}.c:16:1: error: 'long _Float16' is invalid
// CHECK-NEXT: {{.*}}.c:17:1: error: 'short _Float16' is invalid
// CHECK-NEXT: {{.*}}.c:18:1: error: '_Float16' cannot be signed or unsigned
// CHECK-NEXT: {{.*}}.c:19:10: error: cannot combine with previous '_Float16' declaration specifier
// CHECK-NEXT: {{.*}}.c:20:5: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:21:1: error: imaginary types are not supported
// CHECK-NEXT: {{.*}}.c:22:5: error: cannot combine with previous 'int' declaration specifier
// CHECK-NEXT: {{.*}}.c:22:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:23:6: warning: a function declaration without a prototype is deprecated in all versions of C and is treated as a zero-parameter prototype in C23, conflicting with a subsequent declaration
// CHECK-NEXT: {{.*}}.c:24:6: note: conflicting prototype is here
// CHECK-NEXT: {{.*}}.c:45:16: warning: magnitude of floating-point constant too large for type '_Float16'; maximum is 65504
// CHECK-NEXT: {{.*}}.c:46:16: warning: magnitude of floating-point constant too small for type '_Float16'; minimum is 5.9605E-8
// CHECK-NEXT: {{.*}}.c:47:16: error: static assertion failed due to requirement '1.5F16 == 2':{{ $}}
// CHECK-NEXT: {{.*}}.c:48:16: error: static assertion failed due to requirement '0.099976F16 + 0.19995F16 == 1':{{ $}}
// CHECK-NEXT: {{.*}}.c:48:32: note: expression evaluates to '0.2998 == 1'
// CHECK-NEXT: {{.*}}.c:49:12: warning: magnitude of floating-point constant too large for type '_Float16'; maximum is 65504
// CHECK-NEXT: {{.*}}.c:49:5: error: variable length array declaration not allowed at file scope
// CHECK-NEXT: {{^}}END{{$}}
