// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; for t in x86_64-linux-gnu arm64-apple-macos; do r=1; while [ $r -le 16 ]; do o --target=$t -DROW=$r; r=$((r+1)); done; done; echo END; } | %filecheck %s

// The attributes of a declaration of, or a reference to, a structure, union or enumeration after
// its definition, as Clang 18 takes them: each it keeps on a tag is `attribute declaration must
// precede definition` unless the definition has it, its own or a declaration's before it
// (`ms_struct` included, which subc rejects only where it would lay a record out); the others give
// their own diagnostics; a reference to an enumeration ignores them. Each row alone, selected by
// ROW.
// clang-format off
#if ROW == 1
struct S { int x; };
struct __attribute__((packed)) S;
struct __attribute__((packed)) S *p;
union U { int x; };
union __attribute__((packed)) U;
enum E { A };
enum __attribute__((packed)) E;
enum __attribute__((packed)) E *q;
#endif
#if ROW == 2
struct S { int x; };
struct __attribute__((aligned(8))) S;
struct __attribute__((aligned(8))) S *p;
union U { int x; };
union __attribute__((aligned(8))) U;
enum E { A };
enum __attribute__((aligned(8))) E;
enum __attribute__((aligned(8))) E *q;
#endif
#if ROW == 3
struct S { int x; };
struct __attribute__((aligned)) S;
struct __attribute__((aligned)) S *p;
union U { int x; };
union __attribute__((aligned)) U;
enum E { A };
enum __attribute__((aligned)) E;
enum __attribute__((aligned)) E *q;
#endif
#if ROW == 4
struct S { int x; };
struct __attribute__((deprecated)) S;
struct __attribute__((deprecated)) S *p;
union U { int x; };
union __attribute__((deprecated)) U;
enum E { A };
enum __attribute__((deprecated)) E;
enum __attribute__((deprecated)) E *q;
#endif
#if ROW == 5
struct S { int x; };
struct __attribute__((deprecated("m"))) S;
struct __attribute__((deprecated("m"))) S *p;
union U { int x; };
union __attribute__((deprecated("m"))) U;
enum E { A };
enum __attribute__((deprecated("m"))) E;
enum __attribute__((deprecated("m"))) E *q;
#endif
#if ROW == 6
struct S { int x; };
struct __attribute__((unused)) S;
struct __attribute__((unused)) S *p;
union U { int x; };
union __attribute__((unused)) U;
enum E { A };
enum __attribute__((unused)) E;
enum __attribute__((unused)) E *q;
#endif
#if ROW == 7
struct S { int x; };
struct __attribute__((may_alias)) S;
struct __attribute__((may_alias)) S *p;
union U { int x; };
union __attribute__((may_alias)) U;
enum E { A };
enum __attribute__((may_alias)) E;
enum __attribute__((may_alias)) E *q;
#endif
#if ROW == 8
struct S { int x; };
struct __attribute__((ms_struct)) S;
struct __attribute__((ms_struct)) S *p;
union U { int x; };
union __attribute__((ms_struct)) U;
enum E { A };
enum __attribute__((ms_struct)) E;
enum __attribute__((ms_struct)) E *q;
#endif
#if ROW == 9
struct S { int x; };
struct __attribute__((mode(QI))) S;
struct __attribute__((mode(QI))) S *p;
union U { int x; };
union __attribute__((mode(QI))) U;
enum E { A };
enum __attribute__((mode(QI))) E;
enum __attribute__((mode(QI))) E *q;
#endif
#if ROW == 10
struct S { int x; };
struct __attribute__((noreturn)) S;
struct __attribute__((noreturn)) S *p;
union U { int x; };
union __attribute__((noreturn)) U;
enum E { A };
enum __attribute__((noreturn)) E;
enum __attribute__((noreturn)) E *q;
#endif
#if ROW == 11
struct S { int x; };
struct __attribute__((foo)) S;
struct __attribute__((foo)) S *p;
union U { int x; };
union __attribute__((foo)) U;
enum E { A };
enum __attribute__((foo)) E;
enum __attribute__((foo)) E *q;
#endif
#if ROW == 12
struct S { int x; };
struct __attribute__((packed, aligned(8))) S;
struct __attribute__((packed, aligned(8))) S *p;
union U { int x; };
union __attribute__((packed, aligned(8))) U;
enum E { A };
enum __attribute__((packed, aligned(8))) E;
enum __attribute__((packed, aligned(8))) E *q;
#endif
#if ROW == 13
struct S { int x; };
struct __attribute__((packed(1))) S;
struct __attribute__((aligned(3))) S;
struct __attribute__((transparent_union)) S;
union U { int x; };
union __attribute__((transparent_union)) U;
union __attribute__((transparent_union)) U *pu;
struct __attribute__((aligned(4))) T { int x; };
struct __attribute__((aligned(8))) T;
struct V { int x; } __attribute__((packed));
struct __attribute__((packed)) V;
struct __attribute__((deprecated)) W { int x; };
struct __attribute__((deprecated("z"))) W;
struct X { int x; };
struct X; struct __attribute__((packed)) X;
struct Y;
struct __attribute__((packed)) Y;
struct Y { char c; int i; };
struct __attribute__((packed)) Y *py;
_Static_assert(sizeof(struct S) == 4, "");
struct Z { int x; };
struct __attribute__((foo, packed)) Z;
#endif
#if ROW == 14
enum E : int { A };
enum __attribute__((aligned(8))) E : int;
enum __attribute__((packed)) E : int;
_Static_assert(_Alignof(enum E) == 4, "");
#endif
#if ROW == 15
struct T { int x; };
struct __attribute__((ms_struct)) T *q;
struct __attribute__((ms_struct)) T;
#endif
#if ROW == 16
enum __attribute__((aligned(8))) E : char;
enum E : char { A };
enum __attribute__((aligned(8))) E : char;
enum __attribute__((packed)) F : char;
enum F : char { B };
enum __attribute__((packed)) F : char;
enum __attribute__((unused)) G : char;
enum G : char { C };
enum __attribute__((unused, aligned(4))) G : char;
#endif

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=1{{$}}
// CHECK-NEXT: {{.*}}.c:12:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:11:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:11:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:14:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:16:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=2{{$}}
// CHECK-NEXT: {{.*}}.c:22:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:21:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:21:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:24:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:26:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=3{{$}}
// CHECK-NEXT: {{.*}}.c:32:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:31:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:31:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:34:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:36:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=4{{$}}
// CHECK-NEXT: {{.*}}.c:42:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:41:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:43:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:41:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:45:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:44:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:46:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=5{{$}}
// CHECK-NEXT: {{.*}}.c:52:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:51:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:51:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:54:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:56:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=6{{$}}
// CHECK-NEXT: {{.*}}.c:62:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:61:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:63:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:61:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:64:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:67:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:66:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=7{{$}}
// CHECK-NEXT: {{.*}}.c:72:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:71:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:73:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:71:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:75:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:74:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:77:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:76:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=8{{$}}
// CHECK-NEXT: {{.*}}.c:82:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:81:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:83:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:81:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:85:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:84:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:87:21: warning: 'ms_struct' attribute only applies to structs, unions, and classes
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=9{{$}}
// CHECK-NEXT: {{.*}}.c:92:23: error: 'mode' attribute only applies to variables, enums, typedefs, and non-static data members
// CHECK-NEXT: {{.*}}.c:93:23: error: 'mode' attribute only applies to variables, enums, typedefs, and non-static data members
// CHECK-NEXT: {{.*}}.c:95:22: error: 'mode' attribute only applies to variables, enums, typedefs, and non-static data members
// CHECK-NEXT: {{.*}}.c:97:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:96:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=10{{$}}
// CHECK-NEXT: {{.*}}.c:102:23: warning: 'noreturn' attribute only applies to functions and methods
// CHECK-NEXT: {{.*}}.c:103:23: warning: 'noreturn' attribute only applies to functions and methods
// CHECK-NEXT: {{.*}}.c:105:22: warning: 'noreturn' attribute only applies to functions and methods
// CHECK-NEXT: {{.*}}.c:107:21: warning: 'noreturn' attribute only applies to functions and methods
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=11{{$}}
// CHECK-NEXT: {{.*}}.c:112:23: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:113:23: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:115:22: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:117:21: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=12{{$}}
// CHECK-NEXT: {{.*}}.c:122:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:121:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:122:31: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:121:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:123:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:121:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:123:31: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:121:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:125:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:124:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:125:30: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:124:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:127:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:126:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:127:29: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:126:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=13{{$}}
// CHECK-NEXT: {{.*}}.c:132:23: error: 'packed' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:133:23: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:134:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:134:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:136:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:136:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:137:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:137:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:145:33: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:144:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:152:23: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:152:28: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:151:8: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=14{{$}}
// CHECK-NEXT: {{.*}}.c:156:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:155:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:157:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:155:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=15{{$}}
// CHECK-NEXT: {{.*}}.c:162:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:161:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:163:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:161:8: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=x86_64-linux-gnu -DROW=16{{$}}
// CHECK-NEXT: {{.*}}.c:174:29: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:173:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=1{{$}}
// CHECK-NEXT: {{.*}}.c:12:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:11:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:13:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:11:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:15:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:14:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:17:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:16:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=2{{$}}
// CHECK-NEXT: {{.*}}.c:22:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:21:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:23:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:21:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:25:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:24:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:27:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:26:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=3{{$}}
// CHECK-NEXT: {{.*}}.c:32:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:31:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:33:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:31:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:35:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:34:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:37:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:36:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=4{{$}}
// CHECK-NEXT: {{.*}}.c:42:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:41:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:43:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:41:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:45:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:44:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:47:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:46:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=5{{$}}
// CHECK-NEXT: {{.*}}.c:52:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:51:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:53:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:51:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:55:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:54:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:57:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:56:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=6{{$}}
// CHECK-NEXT: {{.*}}.c:62:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:61:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:63:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:61:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:65:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:64:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:67:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:66:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=7{{$}}
// CHECK-NEXT: {{.*}}.c:72:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:71:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:73:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:71:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:75:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:74:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:77:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:76:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=8{{$}}
// CHECK-NEXT: {{.*}}.c:82:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:81:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:83:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:81:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:85:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:84:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:87:21: warning: 'ms_struct' attribute only applies to structs, unions, and classes
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=9{{$}}
// CHECK-NEXT: {{.*}}.c:92:23: error: 'mode' attribute only applies to variables, enums, typedefs, and non-static data members
// CHECK-NEXT: {{.*}}.c:93:23: error: 'mode' attribute only applies to variables, enums, typedefs, and non-static data members
// CHECK-NEXT: {{.*}}.c:95:22: error: 'mode' attribute only applies to variables, enums, typedefs, and non-static data members
// CHECK-NEXT: {{.*}}.c:97:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:96:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=10{{$}}
// CHECK-NEXT: {{.*}}.c:102:23: warning: 'noreturn' attribute only applies to functions and methods
// CHECK-NEXT: {{.*}}.c:103:23: warning: 'noreturn' attribute only applies to functions and methods
// CHECK-NEXT: {{.*}}.c:105:22: warning: 'noreturn' attribute only applies to functions and methods
// CHECK-NEXT: {{.*}}.c:107:21: warning: 'noreturn' attribute only applies to functions and methods
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=11{{$}}
// CHECK-NEXT: {{.*}}.c:112:23: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:113:23: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:115:22: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:117:21: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=12{{$}}
// CHECK-NEXT: {{.*}}.c:122:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:121:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:122:31: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:121:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:123:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:121:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:123:31: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:121:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:125:22: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:124:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:125:30: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:124:7: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:127:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:126:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:127:29: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:126:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=13{{$}}
// CHECK-NEXT: {{.*}}.c:132:23: error: 'packed' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:133:23: error: requested alignment is not a power of 2
// CHECK-NEXT: {{.*}}.c:134:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:134:23: warning: 'transparent_union' attribute only applies to unions
// CHECK-NEXT: {{.*}}.c:136:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:136:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:137:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:137:22: warning: transparent_union attribute can only be applied to a union definition; attribute ignored
// CHECK-NEXT: {{.*}}.c:145:33: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:144:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:152:23: warning: unknown attribute 'foo' ignored
// CHECK-NEXT: {{.*}}.c:152:28: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:151:8: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=14{{$}}
// CHECK-NEXT: {{.*}}.c:156:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:155:6: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:157:21: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:155:6: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=15{{$}}
// CHECK-NEXT: {{.*}}.c:162:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:161:8: note: previous definition is here
// CHECK-NEXT: {{.*}}.c:163:23: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:161:8: note: previous definition is here
// CHECK-NEXT: {{^}}== --target=arm64-apple-macos -DROW=16{{$}}
// CHECK-NEXT: {{.*}}.c:174:29: warning: attribute declaration must precede definition
// CHECK-NEXT: {{.*}}.c:173:6: note: previous definition is here
// CHECK-NEXT: {{^}}END{{$}}
