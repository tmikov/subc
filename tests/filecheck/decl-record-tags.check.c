// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^([^ ]+:[0-9]+:[0-9]+: |(warning|error): )'; }; echo BEGIN; o; o -pedantic; o -pedantic-errors; echo END; } | %filecheck %s

// Tags (C11 6.7.2.3) as Clang 18 reports them: redefinitions (nested ones too), the wrong
// keyword (a structure and a union keep the earlier kind; an enumeration makes a new anonymous
// tag), forward references to enumerations, tags declared in parameters, declarations of a tag
// alone with specifiers and attributes that apply to nothing, anonymous tags that are not
// definitions, tags defined in members (declared outside the record), and tentative
// definitions of an incomplete type at the end of the file.
// clang-format off
struct S { int a; };
struct S { int a; };
union U { int a; };
union U { int a; };
enum E { A };
enum E { B };
struct N { struct N { int x; } m; };
struct S2 { int a; };
union S2 u;
struct T2;
union T2 *p;
enum E2 { A2 };
struct E2 *q;
union U2;
struct U2 { int a; };
_Static_assert(sizeof(union U2) == 4, "the union keeps its kind");
enum F;
enum G *pg;
enum G g;
enum F { F1 };
enum F;
enum H { H1 } h;
enum H *ph;
void f1(struct P { int x; } p);
struct R { int y; } g1(void);
void h1(struct Q *q);
struct Q *q2;
void f2(union PU *);
struct O { struct In { int x; } in; enum OE { OE1 } e; };
struct In vin;
_Static_assert(sizeof(struct In) == 4 && OE1 == 0, "defined in a member, declared outside");
static struct S3 { int x; };
const struct S4;
volatile struct S5 { int x; };
_Alignas(8) struct S6 { int x; };
__attribute__((aligned(8), unused)) union U7 { int x; };
_Thread_local struct S8 { int x; };
typedef struct S9 { int x; };
struct;
struct *p3;
enum;
enum *q3;
inline struct S10;
extern enum E11 { E11A };
__attribute__((unused)) struct S12 { int x; };
struct S13 { int y; } __attribute__((unused));
const volatile struct S14;
struct { int y; };
union { int z; };
enum { };
struct S15 *p15;
struct S15 { int a; };
struct S15 s15;
_Static_assert(sizeof(struct S15) == 4, "completed later");
struct I16 i16;
static int z16[];
int i17;
struct I18 i18, *p18;
_Static_assert(sizeof(struct) == 1, "an anonymous structure that is no definition");
_Static_assert(sizeof(const) == 4, "no type specifier");
struct I19 i19;
struct I19 i19;
int z20[];
int z20[];
int z21[]; int z21[2];

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:11:8: error: redefinition of 'S'
// CHECK-NEXT: {{.*}}.c:10:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:7: error: redefinition of 'U'
// CHECK-NEXT: {{.*}}.c:12:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:6: error: redefinition of 'E'
// CHECK-NEXT: {{.*}}.c:14:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:19: error: nested redefinition of 'N'
// CHECK-NEXT: {{.*}}.c:16:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:1: error: use of 'S2' with tag type that does not match previous declaration
// CHECK-NEXT: {{.*}}.c:17:8: note: previous use is here
// CHECK-NEXT: {{.*}}.c:20:1: error: use of 'T2' with tag type that does not match previous declaration
// CHECK-NEXT: {{.*}}.c:19:8: note: previous use is here
// CHECK-NEXT: {{.*}}.c:22:1: error: use of 'E2' with tag type that does not match previous declaration
// CHECK-NEXT: {{.*}}.c:21:6: note: previous use is here
// CHECK-NEXT: {{.*}}.c:24:1: error: use of 'U2' with tag type that does not match previous declaration
// CHECK-NEXT: {{.*}}.c:23:7: note: previous use is here
// CHECK-NEXT: {{.*}}.c:33:16: warning: declaration of 'struct P' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:35:16: warning: declaration of 'struct Q' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:37:15: warning: declaration of 'union PU' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:41:1: warning: 'static' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:42:1: warning: 'const' ignored on this declaration
// CHECK-NEXT: {{^}}warning: 'volatile' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:44:1: warning: '_Alignas' attribute ignored
// CHECK-NEXT: {{.*}}.c:45:16: warning: attribute 'aligned' is ignored, place it after "union" to apply attribute to type declaration
// CHECK-NEXT: {{.*}}.c:45:28: warning: attribute 'unused' is ignored, place it after "union" to apply attribute to type declaration
// CHECK-NEXT: {{.*}}.c:46:1: warning: '_Thread_local' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:47:1: warning: typedef requires a name
// CHECK-NEXT: {{.*}}.c:48:1: error: declaration of anonymous struct must be a definition
// CHECK-NEXT: {{.*}}.c:48:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:49:1: error: declaration of anonymous struct must be a definition
// CHECK-NEXT: {{.*}}.c:49:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:50:5: error: expected identifier or '{'
// CHECK-NEXT: {{.*}}.c:51:6: error: expected identifier or '{'
// CHECK-NEXT: {{.*}}.c:52:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:53:1: warning: 'extern' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:54:16: warning: attribute 'unused' is ignored, place it after "struct" to apply attribute to type declaration
// CHECK-NEXT: {{.*}}.c:56:1: warning: 'const' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:56:1: warning: 'volatile' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:57:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:58:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:59:8: error: use of empty enum
// CHECK-NEXT: {{.*}}.c:68:23: error: declaration of anonymous struct must be a definition
// CHECK-NEXT: {{.*}}.c:68:37: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:68:37: error: expected ')'
// CHECK-NEXT: {{.*}}.c:68:22: note: to match this '('
// CHECK-NEXT: {{.*}}.c:69:28: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:28:8: error: tentative definition has type 'enum G' that is never completed
// CHECK-NEXT: {{.*}}.c:27:6: note: forward declaration of 'enum G'
// CHECK-NEXT: {{.*}}.c:64:12: error: tentative definition has type 'struct I16' that is never completed
// CHECK-NEXT: {{.*}}.c:64:8: note: forward declaration of 'struct I16'
// CHECK-NEXT: {{.*}}.c:65:12: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{.*}}.c:67:12: error: tentative definition has type 'struct I18' that is never completed
// CHECK-NEXT: {{.*}}.c:67:8: note: forward declaration of 'struct I18'
// CHECK-NEXT: {{.*}}.c:71:12: error: tentative definition has type 'struct I19' that is never completed
// CHECK-NEXT: {{.*}}.c:70:8: note: forward declaration of 'struct I19'
// CHECK-NEXT: {{.*}}.c:73:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{^}}== -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:11:8: error: redefinition of 'S'
// CHECK-NEXT: {{.*}}.c:10:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:7: error: redefinition of 'U'
// CHECK-NEXT: {{.*}}.c:12:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:6: error: redefinition of 'E'
// CHECK-NEXT: {{.*}}.c:14:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:19: error: nested redefinition of 'N'
// CHECK-NEXT: {{.*}}.c:16:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:1: error: use of 'S2' with tag type that does not match previous declaration
// CHECK-NEXT: {{.*}}.c:17:8: note: previous use is here
// CHECK-NEXT: {{.*}}.c:20:1: error: use of 'T2' with tag type that does not match previous declaration
// CHECK-NEXT: {{.*}}.c:19:8: note: previous use is here
// CHECK-NEXT: {{.*}}.c:22:1: error: use of 'E2' with tag type that does not match previous declaration
// CHECK-NEXT: {{.*}}.c:21:6: note: previous use is here
// CHECK-NEXT: {{.*}}.c:24:1: error: use of 'U2' with tag type that does not match previous declaration
// CHECK-NEXT: {{.*}}.c:23:7: note: previous use is here
// CHECK-NEXT: {{.*}}.c:26:6: warning: ISO C forbids forward references to 'enum' types
// CHECK-NEXT: {{.*}}.c:27:6: warning: ISO C forbids forward references to 'enum' types
// CHECK-NEXT: {{.*}}.c:30:6: warning: redeclaration of already-defined enum 'F' is a GNU extension
// CHECK-NEXT: {{.*}}.c:29:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:16: warning: declaration of 'struct P' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:35:16: warning: declaration of 'struct Q' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:37:15: warning: declaration of 'union PU' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:41:1: warning: 'static' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:42:1: warning: 'const' ignored on this declaration
// CHECK-NEXT: {{^}}warning: 'volatile' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:44:1: warning: '_Alignas' attribute ignored
// CHECK-NEXT: {{.*}}.c:45:16: warning: attribute 'aligned' is ignored, place it after "union" to apply attribute to type declaration
// CHECK-NEXT: {{.*}}.c:45:28: warning: attribute 'unused' is ignored, place it after "union" to apply attribute to type declaration
// CHECK-NEXT: {{.*}}.c:46:1: warning: '_Thread_local' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:47:1: warning: typedef requires a name
// CHECK-NEXT: {{.*}}.c:48:1: error: declaration of anonymous struct must be a definition
// CHECK-NEXT: {{.*}}.c:48:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:49:1: error: declaration of anonymous struct must be a definition
// CHECK-NEXT: {{.*}}.c:49:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:50:5: error: expected identifier or '{'
// CHECK-NEXT: {{.*}}.c:51:6: error: expected identifier or '{'
// CHECK-NEXT: {{.*}}.c:52:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:53:1: warning: 'extern' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:54:16: warning: attribute 'unused' is ignored, place it after "struct" to apply attribute to type declaration
// CHECK-NEXT: {{.*}}.c:56:1: warning: 'const' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:56:1: warning: 'volatile' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:57:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:58:1: warning: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:59:8: error: use of empty enum
// CHECK-NEXT: {{.*}}.c:68:23: error: declaration of anonymous struct must be a definition
// CHECK-NEXT: {{.*}}.c:68:37: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:68:37: error: expected ')'
// CHECK-NEXT: {{.*}}.c:68:22: note: to match this '('
// CHECK-NEXT: {{.*}}.c:69:28: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:28:8: error: tentative definition has type 'enum G' that is never completed
// CHECK-NEXT: {{.*}}.c:27:6: note: forward declaration of 'enum G'
// CHECK-NEXT: {{.*}}.c:64:12: error: tentative definition has type 'struct I16' that is never completed
// CHECK-NEXT: {{.*}}.c:64:8: note: forward declaration of 'struct I16'
// CHECK-NEXT: {{.*}}.c:65:12: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{.*}}.c:67:12: error: tentative definition has type 'struct I18' that is never completed
// CHECK-NEXT: {{.*}}.c:67:8: note: forward declaration of 'struct I18'
// CHECK-NEXT: {{.*}}.c:71:12: error: tentative definition has type 'struct I19' that is never completed
// CHECK-NEXT: {{.*}}.c:70:8: note: forward declaration of 'struct I19'
// CHECK-NEXT: {{.*}}.c:73:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{^}}== -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:11:8: error: redefinition of 'S'
// CHECK-NEXT: {{.*}}.c:10:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:7: error: redefinition of 'U'
// CHECK-NEXT: {{.*}}.c:12:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:6: error: redefinition of 'E'
// CHECK-NEXT: {{.*}}.c:14:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:16:19: error: nested redefinition of 'N'
// CHECK-NEXT: {{.*}}.c:16:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:18:1: error: use of 'S2' with tag type that does not match previous declaration
// CHECK-NEXT: {{.*}}.c:17:8: note: previous use is here
// CHECK-NEXT: {{.*}}.c:20:1: error: use of 'T2' with tag type that does not match previous declaration
// CHECK-NEXT: {{.*}}.c:19:8: note: previous use is here
// CHECK-NEXT: {{.*}}.c:22:1: error: use of 'E2' with tag type that does not match previous declaration
// CHECK-NEXT: {{.*}}.c:21:6: note: previous use is here
// CHECK-NEXT: {{.*}}.c:24:1: error: use of 'U2' with tag type that does not match previous declaration
// CHECK-NEXT: {{.*}}.c:23:7: note: previous use is here
// CHECK-NEXT: {{.*}}.c:26:6: error: ISO C forbids forward references to 'enum' types
// CHECK-NEXT: {{.*}}.c:27:6: error: ISO C forbids forward references to 'enum' types
// CHECK-NEXT: {{.*}}.c:30:6: error: redeclaration of already-defined enum 'F' is a GNU extension
// CHECK-NEXT: {{.*}}.c:29:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:16: warning: declaration of 'struct P' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:35:16: warning: declaration of 'struct Q' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:37:15: warning: declaration of 'union PU' will not be visible outside of this function
// CHECK-NEXT: {{.*}}.c:41:1: warning: 'static' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:42:1: warning: 'const' ignored on this declaration
// CHECK-NEXT: {{^}}warning: 'volatile' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:44:1: warning: '_Alignas' attribute ignored
// CHECK-NEXT: {{.*}}.c:45:16: warning: attribute 'aligned' is ignored, place it after "union" to apply attribute to type declaration
// CHECK-NEXT: {{.*}}.c:45:28: warning: attribute 'unused' is ignored, place it after "union" to apply attribute to type declaration
// CHECK-NEXT: {{.*}}.c:46:1: warning: '_Thread_local' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:47:1: error: typedef requires a name
// CHECK-NEXT: {{.*}}.c:48:1: error: declaration of anonymous struct must be a definition
// CHECK-NEXT: {{.*}}.c:48:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:49:1: error: declaration of anonymous struct must be a definition
// CHECK-NEXT: {{.*}}.c:49:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:50:5: error: expected identifier or '{'
// CHECK-NEXT: {{.*}}.c:51:6: error: expected identifier or '{'
// CHECK-NEXT: {{.*}}.c:52:1: error: 'inline' can only appear on functions
// CHECK-NEXT: {{.*}}.c:53:1: warning: 'extern' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:54:16: warning: attribute 'unused' is ignored, place it after "struct" to apply attribute to type declaration
// CHECK-NEXT: {{.*}}.c:56:1: warning: 'const' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:56:1: warning: 'volatile' ignored on this declaration
// CHECK-NEXT: {{.*}}.c:57:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:58:1: error: declaration does not declare anything
// CHECK-NEXT: {{.*}}.c:59:8: error: use of empty enum
// CHECK-NEXT: {{.*}}.c:68:23: error: declaration of anonymous struct must be a definition
// CHECK-NEXT: {{.*}}.c:68:37: error: type name requires a specifier or qualifier
// CHECK-NEXT: {{.*}}.c:68:37: error: expected ')'
// CHECK-NEXT: {{.*}}.c:68:22: note: to match this '('
// CHECK-NEXT: {{.*}}.c:69:28: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:28:8: error: tentative definition has type 'enum G' that is never completed
// CHECK-NEXT: {{.*}}.c:27:6: note: forward declaration of 'enum G'
// CHECK-NEXT: {{.*}}.c:64:12: error: tentative definition has type 'struct I16' that is never completed
// CHECK-NEXT: {{.*}}.c:64:8: note: forward declaration of 'struct I16'
// CHECK-NEXT: {{.*}}.c:65:12: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{.*}}.c:67:12: error: tentative definition has type 'struct I18' that is never completed
// CHECK-NEXT: {{.*}}.c:67:8: note: forward declaration of 'struct I18'
// CHECK-NEXT: {{.*}}.c:71:12: error: tentative definition has type 'struct I19' that is never completed
// CHECK-NEXT: {{.*}}.c:70:8: note: forward declaration of 'struct I19'
// CHECK-NEXT: {{.*}}.c:73:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: {{^}}END{{$}}
