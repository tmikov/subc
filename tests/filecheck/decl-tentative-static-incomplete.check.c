// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o --target=x86_64-linux-gnu; o --target=x86_64-linux-gnu -pedantic; o --target=x86_64-linux-gnu -pedantic-errors; o --target=x86_64-linux-gnu -w; echo END; } | %filecheck %s

// A tentative definition with `static` of an incomplete type that is not an array (C11
// 6.9.2p3), as Clang 18 reports it: an extension warning on by default with its note, on the
// first declaration only; arrays of incomplete type, an initializer and `extern` are reported
// otherwise; the end of the translation unit reports the types never completed.
// clang-format off
static struct S x; struct S { int x; };
static struct T y;
static struct T y2[];
static struct T y3[2];
static enum E z;
static void *p;
static struct U w; static struct U w;
struct V; static struct V v1;
extern struct W w1; static struct W w2;
typedef struct S2 TS2; static TS2 t2;
static union Q q;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}.c:8:17: warning: tentative definition of variable with internal linkage has incomplete non-array type 'struct S'
// CHECK-NEXT: {{.*}}.c:8:15: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:9:17: warning: tentative definition of variable with internal linkage has incomplete non-array type 'struct T'
// CHECK-NEXT: {{.*}}.c:9:15: note: forward declaration of 'struct T'
// CHECK-NEXT: {{.*}}.c:10:19: error: array has incomplete element type 'struct T'
// CHECK-NEXT: {{.*}}.c:9:15: note: forward declaration of 'struct T'
// CHECK-NEXT: {{.*}}.c:11:19: error: array has incomplete element type 'struct T'
// CHECK-NEXT: {{.*}}.c:9:15: note: forward declaration of 'struct T'
// CHECK-NEXT: {{.*}}.c:12:15: warning: tentative definition of variable with internal linkage has incomplete non-array type 'enum E'
// CHECK-NEXT: {{.*}}.c:12:13: note: forward declaration of 'enum E'
// CHECK-NEXT: {{.*}}.c:14:17: warning: tentative definition of variable with internal linkage has incomplete non-array type 'struct U'
// CHECK-NEXT: {{.*}}.c:14:15: note: forward declaration of 'struct U'
// CHECK-NEXT: {{.*}}.c:15:27: warning: tentative definition of variable with internal linkage has incomplete non-array type 'struct V'
// CHECK-NEXT: {{.*}}.c:15:8: note: forward declaration of 'struct V'
// CHECK-NEXT: {{.*}}.c:16:37: warning: tentative definition of variable with internal linkage has incomplete non-array type 'struct W'
// CHECK-NEXT: {{.*}}.c:16:15: note: forward declaration of 'struct W'
// CHECK-NEXT: {{.*}}.c:17:35: warning: tentative definition of variable with internal linkage has incomplete non-array type 'TS2' (aka 'struct S2')
// CHECK-NEXT: {{.*}}.c:17:16: note: forward declaration of 'struct S2'
// CHECK-NEXT: {{.*}}.c:18:16: warning: tentative definition of variable with internal linkage has incomplete non-array type 'union Q'
// CHECK-NEXT: {{.*}}.c:18:14: note: forward declaration of 'union Q'
// CHECK-NEXT: {{.*}}.c:9:17: error: tentative definition has type 'struct T' that is never completed
// CHECK-NEXT: {{.*}}.c:9:15: note: forward declaration of 'struct T'
// CHECK-NEXT: {{.*}}.c:12:15: error: tentative definition has type 'enum E' that is never completed
// CHECK-NEXT: {{.*}}.c:12:13: note: forward declaration of 'enum E'
// CHECK-NEXT: {{.*}}.c:14:36: error: tentative definition has type 'struct U' that is never completed
// CHECK-NEXT: {{.*}}.c:14:15: note: forward declaration of 'struct U'
// CHECK-NEXT: {{.*}}.c:15:27: error: tentative definition has type 'struct V' that is never completed
// CHECK-NEXT: {{.*}}.c:15:8: note: forward declaration of 'struct V'
// CHECK-NEXT: {{.*}}.c:16:37: error: tentative definition has type 'struct W' that is never completed
// CHECK-NEXT: {{.*}}.c:16:15: note: forward declaration of 'struct W'
// CHECK-NEXT: {{.*}}.c:17:35: error: tentative definition has type 'TS2' (aka 'struct S2') that is never completed
// CHECK-NEXT: {{.*}}.c:17:16: note: forward declaration of 'struct S2'
// CHECK-NEXT: {{.*}}.c:18:16: error: tentative definition has type 'union Q' that is never completed
// CHECK-NEXT: {{.*}}.c:18:14: note: forward declaration of 'union Q'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:8:17: warning: tentative definition of variable with internal linkage has incomplete non-array type 'struct S'
// CHECK-NEXT: {{.*}}.c:8:15: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:9:17: warning: tentative definition of variable with internal linkage has incomplete non-array type 'struct T'
// CHECK-NEXT: {{.*}}.c:9:15: note: forward declaration of 'struct T'
// CHECK-NEXT: {{.*}}.c:10:19: error: array has incomplete element type 'struct T'
// CHECK-NEXT: {{.*}}.c:9:15: note: forward declaration of 'struct T'
// CHECK-NEXT: {{.*}}.c:11:19: error: array has incomplete element type 'struct T'
// CHECK-NEXT: {{.*}}.c:9:15: note: forward declaration of 'struct T'
// CHECK-NEXT: {{.*}}.c:12:13: warning: ISO C forbids forward references to 'enum' types
// CHECK-NEXT: {{.*}}.c:12:15: warning: tentative definition of variable with internal linkage has incomplete non-array type 'enum E'
// CHECK-NEXT: {{.*}}.c:12:13: note: forward declaration of 'enum E'
// CHECK-NEXT: {{.*}}.c:14:17: warning: tentative definition of variable with internal linkage has incomplete non-array type 'struct U'
// CHECK-NEXT: {{.*}}.c:14:15: note: forward declaration of 'struct U'
// CHECK-NEXT: {{.*}}.c:15:27: warning: tentative definition of variable with internal linkage has incomplete non-array type 'struct V'
// CHECK-NEXT: {{.*}}.c:15:8: note: forward declaration of 'struct V'
// CHECK-NEXT: {{.*}}.c:16:37: warning: tentative definition of variable with internal linkage has incomplete non-array type 'struct W'
// CHECK-NEXT: {{.*}}.c:16:15: note: forward declaration of 'struct W'
// CHECK-NEXT: {{.*}}.c:17:35: warning: tentative definition of variable with internal linkage has incomplete non-array type 'TS2' (aka 'struct S2')
// CHECK-NEXT: {{.*}}.c:17:16: note: forward declaration of 'struct S2'
// CHECK-NEXT: {{.*}}.c:18:16: warning: tentative definition of variable with internal linkage has incomplete non-array type 'union Q'
// CHECK-NEXT: {{.*}}.c:18:14: note: forward declaration of 'union Q'
// CHECK-NEXT: {{.*}}.c:9:17: error: tentative definition has type 'struct T' that is never completed
// CHECK-NEXT: {{.*}}.c:9:15: note: forward declaration of 'struct T'
// CHECK-NEXT: {{.*}}.c:12:15: error: tentative definition has type 'enum E' that is never completed
// CHECK-NEXT: {{.*}}.c:12:13: note: forward declaration of 'enum E'
// CHECK-NEXT: {{.*}}.c:14:36: error: tentative definition has type 'struct U' that is never completed
// CHECK-NEXT: {{.*}}.c:14:15: note: forward declaration of 'struct U'
// CHECK-NEXT: {{.*}}.c:15:27: error: tentative definition has type 'struct V' that is never completed
// CHECK-NEXT: {{.*}}.c:15:8: note: forward declaration of 'struct V'
// CHECK-NEXT: {{.*}}.c:16:37: error: tentative definition has type 'struct W' that is never completed
// CHECK-NEXT: {{.*}}.c:16:15: note: forward declaration of 'struct W'
// CHECK-NEXT: {{.*}}.c:17:35: error: tentative definition has type 'TS2' (aka 'struct S2') that is never completed
// CHECK-NEXT: {{.*}}.c:17:16: note: forward declaration of 'struct S2'
// CHECK-NEXT: {{.*}}.c:18:16: error: tentative definition has type 'union Q' that is never completed
// CHECK-NEXT: {{.*}}.c:18:14: note: forward declaration of 'union Q'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:8:17: error: tentative definition of variable with internal linkage has incomplete non-array type 'struct S'
// CHECK-NEXT: {{.*}}.c:8:15: note: forward declaration of 'struct S'
// CHECK-NEXT: {{.*}}.c:9:17: error: tentative definition of variable with internal linkage has incomplete non-array type 'struct T'
// CHECK-NEXT: {{.*}}.c:9:15: note: forward declaration of 'struct T'
// CHECK-NEXT: {{.*}}.c:10:19: error: array has incomplete element type 'struct T'
// CHECK-NEXT: {{.*}}.c:9:15: note: forward declaration of 'struct T'
// CHECK-NEXT: {{.*}}.c:11:19: error: array has incomplete element type 'struct T'
// CHECK-NEXT: {{.*}}.c:9:15: note: forward declaration of 'struct T'
// CHECK-NEXT: {{.*}}.c:12:13: error: ISO C forbids forward references to 'enum' types
// CHECK-NEXT: {{.*}}.c:12:15: error: tentative definition of variable with internal linkage has incomplete non-array type 'enum E'
// CHECK-NEXT: {{.*}}.c:12:13: note: forward declaration of 'enum E'
// CHECK-NEXT: {{.*}}.c:14:17: error: tentative definition of variable with internal linkage has incomplete non-array type 'struct U'
// CHECK-NEXT: {{.*}}.c:14:15: note: forward declaration of 'struct U'
// CHECK-NEXT: {{.*}}.c:15:27: error: tentative definition of variable with internal linkage has incomplete non-array type 'struct V'
// CHECK-NEXT: {{.*}}.c:15:8: note: forward declaration of 'struct V'
// CHECK-NEXT: {{.*}}.c:16:37: error: tentative definition of variable with internal linkage has incomplete non-array type 'struct W'
// CHECK-NEXT: {{.*}}.c:16:15: note: forward declaration of 'struct W'
// CHECK-NEXT: {{.*}}.c:17:35: error: tentative definition of variable with internal linkage has incomplete non-array type 'TS2' (aka 'struct S2')
// CHECK-NEXT: {{.*}}.c:17:16: note: forward declaration of 'struct S2'
// CHECK-NEXT: {{.*}}.c:18:16: error: tentative definition of variable with internal linkage has incomplete non-array type 'union Q'
// CHECK-NEXT: {{.*}}.c:18:14: note: forward declaration of 'union Q'
// CHECK-NEXT: {{.*}}.c:9:17: error: tentative definition has type 'struct T' that is never completed
// CHECK-NEXT: {{.*}}.c:9:15: note: forward declaration of 'struct T'
// CHECK-NEXT: {{.*}}.c:12:15: error: tentative definition has type 'enum E' that is never completed
// CHECK-NEXT: {{.*}}.c:12:13: note: forward declaration of 'enum E'
// CHECK-NEXT: {{.*}}.c:14:36: error: tentative definition has type 'struct U' that is never completed
// CHECK-NEXT: {{.*}}.c:14:15: note: forward declaration of 'struct U'
// CHECK-NEXT: {{.*}}.c:15:27: error: tentative definition has type 'struct V' that is never completed
// CHECK-NEXT: {{.*}}.c:15:8: note: forward declaration of 'struct V'
// CHECK-NEXT: {{.*}}.c:16:37: error: tentative definition has type 'struct W' that is never completed
// CHECK-NEXT: {{.*}}.c:16:15: note: forward declaration of 'struct W'
// CHECK-NEXT: {{.*}}.c:17:35: error: tentative definition has type 'TS2' (aka 'struct S2') that is never completed
// CHECK-NEXT: {{.*}}.c:17:16: note: forward declaration of 'struct S2'
// CHECK-NEXT: {{.*}}.c:18:16: error: tentative definition has type 'union Q' that is never completed
// CHECK-NEXT: {{.*}}.c:18:14: note: forward declaration of 'union Q'
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -w{{$}}
// CHECK-NEXT: {{.*}}.c:10:19: error: array has incomplete element type 'struct T'
// CHECK-NEXT: {{.*}}.c:9:15: note: forward declaration of 'struct T'
// CHECK-NEXT: {{.*}}.c:11:19: error: array has incomplete element type 'struct T'
// CHECK-NEXT: {{.*}}.c:9:15: note: forward declaration of 'struct T'
// CHECK-NEXT: {{.*}}.c:9:17: error: tentative definition has type 'struct T' that is never completed
// CHECK-NEXT: {{.*}}.c:9:15: note: forward declaration of 'struct T'
// CHECK-NEXT: {{.*}}.c:12:15: error: tentative definition has type 'enum E' that is never completed
// CHECK-NEXT: {{.*}}.c:12:13: note: forward declaration of 'enum E'
// CHECK-NEXT: {{.*}}.c:14:36: error: tentative definition has type 'struct U' that is never completed
// CHECK-NEXT: {{.*}}.c:14:15: note: forward declaration of 'struct U'
// CHECK-NEXT: {{.*}}.c:15:27: error: tentative definition has type 'struct V' that is never completed
// CHECK-NEXT: {{.*}}.c:15:8: note: forward declaration of 'struct V'
// CHECK-NEXT: {{.*}}.c:16:37: error: tentative definition has type 'struct W' that is never completed
// CHECK-NEXT: {{.*}}.c:16:15: note: forward declaration of 'struct W'
// CHECK-NEXT: {{.*}}.c:17:35: error: tentative definition has type 'TS2' (aka 'struct S2') that is never completed
// CHECK-NEXT: {{.*}}.c:17:16: note: forward declaration of 'struct S2'
// CHECK-NEXT: {{.*}}.c:18:16: error: tentative definition has type 'union Q' that is never completed
// CHECK-NEXT: {{.*}}.c:18:14: note: forward declaration of 'union Q'
// CHECK-NEXT: {{^}}END{{$}}
