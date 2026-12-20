// RUN: { o() { echo "== $*"; %subc -fsyntax-only -ferror-limit=0 "$@" %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; }; echo BEGIN; o; o -pedantic; o -pedantic-errors; echo END; } | %filecheck %s

// _Static_assert at file scope, with Clang's texts: the message, the condition that failed as
// Clang prints it (the operand of a chain of `&&` that failed; literals, casts and `sizeof` as
// Clang spells them), the values of the operands of a comparison, the message as an unevaluated
// string literal, a condition that is not a constant, and the syntax errors.
// clang-format off
_Static_assert(0, "boom");
_Static_assert(1 == 2, "one is " "not two");
_Static_assert(0);
_Static_assert(1, "ok");
_Static_assert(1);
_Static_assert(sizeof(int) == 8, "int is 8");
_Static_assert(sizeof(long) + 1 == 2, "x");
_Static_assert(1.0, "x");
_Static_assert(1, x);
_Static_assert(1, 3);
_Static_assert(0, "tab\there \"quoted\" \x41 end");
_Static_assert(0, L"wide");
_Static_assert(0, u8"utf8");
_Static_assert(0, "a" L"b");
_Static_assert(0, "x\101y");
_Static_assert(0, "été");
_Static_assert(0, "caf\xc3\xa9");
_Static_assert(0, "é");
_Static_assert(0, "\x7f");
_Static_assert(0, "bell\a \b end");
_Static_assert(0, u"w" u"x");
_Static_assert(0, U"w");
_Static_assert(0, "tab\there \"q\" \\ end \' \? \a");
_Static_assert(0, "");
_Static_assert(1 == 2, "");
static_assert(1, "x");

typedef long L;
_Static_assert(sizeof(L) == 4, "a");
_Static_assert(sizeof 1 == 2, "b");
_Static_assert((1 + 2) * 3 == 4, "c");
_Static_assert(1u == 2, "d");
_Static_assert(1L == 2UL, "e");
_Static_assert(-1LL == 2ULL, "f");
_Static_assert('a' == 2, "g");
_Static_assert(L'a' == 2, "h");
_Static_assert('\n' == 3, "i");
_Static_assert((int)1.5 == 2, "j");
_Static_assert(1 ? 0 : 1, "k");
_Static_assert(!1, "l");
_Static_assert(~0 == 1, "m");
_Static_assert(1 && 0, "n");
_Static_assert(1 && 2 == 3 && 4, "o");
_Static_assert(0x10 == 15, "p");
_Static_assert(_Alignof(int) == 8, "q");
_Static_assert(__alignof__(int) == 8, "q2");
_Static_assert(__alignof(int) == 8, "q3");
_Static_assert(sizeof(int[3]) == 8, "r");
_Static_assert((L)3 == 4, "s");
_Static_assert(1 > 2, "t");
_Static_assert(+1 == -1, "u");
_Static_assert(- -1 == 2, "u2");
_Static_assert(1.0 == 2.0, "v");
_Static_assert((char)1 == 2, "w");
_Static_assert(sizeof(char *) == 1, "x");
_Static_assert(1 == 2 || 0, "y");
_Static_assert(__extension__ 0, "z");
_Static_assert(1 << 2 == 3, "aa");
_Static_assert((1, 0), "bb");
_Static_assert(0 ? 1 : 0, "cc");
_Static_assert(sizeof(int) - 4, "dd");
_Static_assert(1 != 1, "ee");
_Static_assert(0x7fffffffffffffff == 1, "ff");
_Static_assert(2147483648 == 1, "gg");
_Static_assert('\0' == 1, "hh");
_Static_assert(u'x' == 1, "ii");
_Static_assert('ab' == 1, "jj");
_Static_assert(1 == (_Bool)2 + 1, "kk");
_Static_assert(1.5f == 2.25, "ll");
_Static_assert(1.5L == 2.25, "mm");
_Static_assert('\0', "c");
_Static_assert(0.0, "d");
_Static_assert(((1 == 2)), "e");
_Static_assert((0), "f");
_Static_assert((1 < 2) == 2, "a");
_Static_assert((1 ? 2 : 3) == 4, "b");
_Static_assert((1, 2) == 3, "c");
_Static_assert(!0 == 2, "d");
_Static_assert((1 && 2) == 3, "e");
_Static_assert(-(1+1) == 3, "f");
_Static_assert((_Bool)1 == 2, "g");
_Static_assert(sizeof(int) * 1.5 == 3, "h");
_Static_assert((1.0 + 2.0) == 4, "i");
_Static_assert((unsigned char)300 == 2, "j");
_Static_assert((signed char)-1 == 2, "k");
_Static_assert((char)-1 == 2, "l");
_Static_assert((char)'a' == 2, "m");
_Static_assert((char)'\n' == 2, "n");
_Static_assert((char)127 == 2, "o");
_Static_assert((char)'\'' == 2, "o2");
_Static_assert((long)1 + 2 == 4, "p");
_Static_assert(4 == (1 ? 2 : 3), "q");
_Static_assert(2147483647 + 1 == 0, "r");
_Static_assert((1 == 2) == 1, "s");
_Static_assert(1 + 1 < 1, "t");
_Static_assert(0 && 1/0, "v");
_Static_assert(1/0 == 0, "w");
_Static_assert(1 == (2 == 2) + 1, "z");
_Static_assert(0 ?: 0, "gnu");
_Static_assert(1 ?: 0 == 2, "gnu2");
_Static_assert((0 ?: 1) == 2, "gnu3");
_Static_assert(sizeof (1) == 2, "se");
_Static_assert(1 && (2 && 0) && 3, "nested");
_Static_assert(1 - 1 && 1, "first");

_Static_assert(1 "x");
_Static_assert 1, "x";
_Static_assert(1, "x")
int after1;
_Static_assert(1, "x" 3);
int after2;
_Static_assert(;
int after3;
__extension__ _Static_assert(0);

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}== {{$}}
// CHECK-NEXT: {{.*}}.c:8:16: error: static assertion failed: boom
// CHECK-NEXT: {{.*}}.c:9:16: error: static assertion failed due to requirement '1 == 2': one is not two
// CHECK-NEXT: {{.*}}.c:10:17: warning: '_Static_assert' with no message is a C23 extension
// CHECK-NEXT: {{.*}}.c:10:16: error: static assertion failed
// CHECK-NEXT: {{.*}}.c:12:17: warning: '_Static_assert' with no message is a C23 extension
// CHECK-NEXT: {{.*}}.c:13:16: error: static assertion failed due to requirement 'sizeof(int) == 8': int is 8
// CHECK-NEXT: {{.*}}.c:13:28: note: expression evaluates to '4 == 8'
// CHECK-NEXT: {{.*}}.c:14:16: error: static assertion failed due to requirement 'sizeof(long) + 1 == 2': x
// CHECK-NEXT: {{.*}}.c:14:33: note: expression evaluates to '9 == 2'
// CHECK-NEXT: {{.*}}.c:16:19: error: expected string literal for diagnostic message in static_assert
// CHECK-NEXT: {{.*}}.c:17:19: error: expected string literal for diagnostic message in static_assert
// CHECK-NEXT: {{.*}}.c:18:41: error: invalid escape sequence '\x41' in an unevaluated string literal
// CHECK-NEXT: {{.*}}.c:19:19: warning: encoding prefix 'L' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:19:16: error: static assertion failed: wide
// CHECK-NEXT: {{.*}}.c:20:19: warning: encoding prefix 'u8' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:20:16: error: static assertion failed: utf8
// CHECK-NEXT: {{.*}}.c:21:23: warning: encoding prefix 'L' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:21:16: error: static assertion failed: ab
// CHECK-NEXT: {{.*}}.c:22:21: error: invalid escape sequence '\101' in an unevaluated string literal
// CHECK-NEXT: {{.*}}.c:23:16: error: static assertion failed: été
// CHECK-NEXT: {{.*}}.c:24:23: error: invalid escape sequence '\xc3' in an unevaluated string literal
// CHECK-NEXT: {{.*}}.c:24:27: error: invalid escape sequence '\xa9' in an unevaluated string literal
// CHECK-NEXT: {{.*}}.c:25:16: error: static assertion failed: é
// CHECK-NEXT: {{.*}}.c:26:20: error: invalid escape sequence '\x7f' in an unevaluated string literal
// CHECK-NEXT: {{.*}}.c:27:16: error: static assertion failed: bell<U+0007> <U+0008> end
// CHECK-NEXT: {{.*}}.c:28:19: warning: encoding prefix 'u' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:28:24: warning: encoding prefix 'u' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:28:16: error: static assertion failed: wx
// CHECK-NEXT: {{.*}}.c:29:19: warning: encoding prefix 'U' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:29:16: error: static assertion failed: w
// CHECK-NEXT: {{.*}}.c:30:16: error: static assertion failed: tab	here "q" \ end ' ? <U+0007>
// CHECK-NEXT: {{.*}}.c:31:16: error: static assertion failed: 
// CHECK-NEXT: {{.*}}.c:32:16: error: static assertion failed due to requirement '1 == 2': 
// CHECK-NEXT: {{.*}}.c:33:15: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:33:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:33:14: note: to match this '('
// CHECK-NEXT: {{.*}}.c:33:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:36:16: error: static assertion failed due to requirement 'sizeof(long) == 4': a
// CHECK-NEXT: {{.*}}.c:36:26: note: expression evaluates to '8 == 4'
// CHECK-NEXT: {{.*}}.c:37:16: error: static assertion failed due to requirement 'sizeof 1 == 2': b
// CHECK-NEXT: {{.*}}.c:37:25: note: expression evaluates to '4 == 2'
// CHECK-NEXT: {{.*}}.c:38:16: error: static assertion failed due to requirement '(1 + 2) * 3 == 4': c
// CHECK-NEXT: {{.*}}.c:38:28: note: expression evaluates to '9 == 4'
// CHECK-NEXT: {{.*}}.c:39:16: error: static assertion failed due to requirement '1U == 2': d
// CHECK-NEXT: {{.*}}.c:40:16: error: static assertion failed due to requirement '1L == 2UL': e
// CHECK-NEXT: {{.*}}.c:41:16: error: static assertion failed due to requirement '-1LL == 2ULL': f
// CHECK-NEXT: {{.*}}.c:42:16: error: static assertion failed due to requirement ''a' == 2': g
// CHECK-NEXT: {{.*}}.c:43:16: error: static assertion failed due to requirement 'L'a' == 2': h
// CHECK-NEXT: {{.*}}.c:44:16: error: static assertion failed due to requirement ''\n' == 3': i
// CHECK-NEXT: {{.*}}.c:45:16: error: static assertion failed due to requirement '(int)1.5 == 2': j
// CHECK-NEXT: {{.*}}.c:45:25: note: expression evaluates to '1 == 2'
// CHECK-NEXT: {{.*}}.c:46:16: error: static assertion failed due to requirement '1 ? 0 : 1': k
// CHECK-NEXT: {{.*}}.c:47:16: error: static assertion failed due to requirement '!1': l
// CHECK-NEXT: {{.*}}.c:48:16: error: static assertion failed due to requirement '~0 == 1': m
// CHECK-NEXT: {{.*}}.c:49:16: error: static assertion failed due to requirement '1 && 0': n
// CHECK-NEXT: {{.*}}.c:50:28: warning: use of logical '&&' with constant operand
// CHECK-NEXT: {{.*}}.c:50:28: note: use '&' for a bitwise operation
// CHECK-NEXT: {{.*}}.c:50:28: note: remove constant to silence this warning
// CHECK-NEXT: {{.*}}.c:50:21: error: static assertion failed due to requirement '2 == 3': o
// CHECK-NEXT: {{.*}}.c:51:16: error: static assertion failed due to requirement '16 == 15': p
// CHECK-NEXT: {{.*}}.c:52:16: error: static assertion failed due to requirement '_Alignof(int) == 8': q
// CHECK-NEXT: {{.*}}.c:52:30: note: expression evaluates to '4 == 8'
// CHECK-NEXT: {{.*}}.c:53:16: error: static assertion failed due to requirement '__alignof(int) == 8': q2
// CHECK-NEXT: {{.*}}.c:53:33: note: expression evaluates to '4 == 8'
// CHECK-NEXT: {{.*}}.c:54:16: error: static assertion failed due to requirement '__alignof(int) == 8': q3
// CHECK-NEXT: {{.*}}.c:54:31: note: expression evaluates to '4 == 8'
// CHECK-NEXT: {{.*}}.c:55:16: error: static assertion failed due to requirement 'sizeof(int[3]) == 8': r
// CHECK-NEXT: {{.*}}.c:55:31: note: expression evaluates to '12 == 8'
// CHECK-NEXT: {{.*}}.c:56:16: error: static assertion failed due to requirement '(long)3 == 4': s
// CHECK-NEXT: {{.*}}.c:56:21: note: expression evaluates to '3 == 4'
// CHECK-NEXT: {{.*}}.c:57:16: error: static assertion failed due to requirement '1 > 2': t
// CHECK-NEXT: {{.*}}.c:58:16: error: static assertion failed due to requirement '+1 == -1': u
// CHECK-NEXT: {{.*}}.c:59:16: error: static assertion failed due to requirement '- -1 == 2': u2
// CHECK-NEXT: {{.*}}.c:60:16: error: static assertion failed due to requirement '1. == 2.': v
// CHECK-NEXT: {{.*}}.c:61:16: error: static assertion failed due to requirement '(char)1 == 2': w
// CHECK-NEXT: {{.*}}.c:61:24: note: expression evaluates to ''<U+0001>' (0x01, 1) == 2'
// CHECK-NEXT: {{.*}}.c:62:16: error: static assertion failed due to requirement 'sizeof(char *) == 1': x
// CHECK-NEXT: {{.*}}.c:62:31: note: expression evaluates to '8 == 1'
// CHECK-NEXT: {{.*}}.c:63:16: error: static assertion failed due to requirement '1 == 2 || 0': y
// CHECK-NEXT: {{.*}}.c:64:16: error: static assertion failed: z
// CHECK-NEXT: {{.*}}.c:65:16: error: static assertion failed due to requirement '1 << 2 == 3': aa
// CHECK-NEXT: {{.*}}.c:65:23: note: expression evaluates to '4 == 3'
// CHECK-NEXT: {{.*}}.c:66:17: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:66:17: error: static assertion failed due to requirement '1 , 0': bb
// CHECK-NEXT: {{.*}}.c:67:16: error: static assertion failed due to requirement '0 ? 1 : 0': cc
// CHECK-NEXT: {{.*}}.c:68:16: error: static assertion failed due to requirement 'sizeof(int) - 4': dd
// CHECK-NEXT: {{.*}}.c:68:28: note: expression evaluates to '4 - 4'
// CHECK-NEXT: {{.*}}.c:69:16: error: static assertion failed due to requirement '1 != 1': ee
// CHECK-NEXT: {{.*}}.c:70:16: error: static assertion failed due to requirement '9223372036854775807L == 1': ff
// CHECK-NEXT: {{.*}}.c:71:16: error: static assertion failed due to requirement '2147483648L == 1': gg
// CHECK-NEXT: {{.*}}.c:72:16: error: static assertion failed due to requirement ''\x00' == 1': hh
// CHECK-NEXT: {{.*}}.c:73:16: error: static assertion failed due to requirement 'u'x' == 1': ii
// CHECK-NEXT: {{.*}}.c:74:16: warning: multi-character character constant
// CHECK-NEXT: {{.*}}.c:74:16: error: static assertion failed due to requirement ''\u6162' == 1': jj
// CHECK-NEXT: {{.*}}.c:75:16: error: static assertion failed due to requirement '1 == (_Bool)2 + 1': kk
// CHECK-NEXT: {{.*}}.c:75:18: note: expression evaluates to '1 == 2'
// CHECK-NEXT: {{.*}}.c:76:16: error: static assertion failed due to requirement '1.5F == 2.25': ll
// CHECK-NEXT: {{.*}}.c:77:16: error: static assertion failed due to requirement '1.5L == 2.25': mm
// CHECK-NEXT: {{.*}}.c:78:16: error: static assertion failed due to requirement ''\x00'': c
// CHECK-NEXT: {{.*}}.c:79:16: error: static assertion failed due to requirement '0.': d
// CHECK-NEXT: {{.*}}.c:80:18: error: static assertion failed due to requirement '1 == 2': e
// CHECK-NEXT: {{.*}}.c:81:16: error: static assertion failed: f
// CHECK-NEXT: {{.*}}.c:82:16: error: static assertion failed due to requirement '(1 < 2) == 2': a
// CHECK-NEXT: {{.*}}.c:83:16: error: static assertion failed due to requirement '(1 ? 2 : 3) == 4': b
// CHECK-NEXT: {{.*}}.c:83:28: note: expression evaluates to '2 == 4'
// CHECK-NEXT: {{.*}}.c:84:17: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:84:16: error: static assertion failed due to requirement '(1 , 2) == 3': c
// CHECK-NEXT: {{.*}}.c:85:16: warning: logical not is only applied to the left hand side of this comparison
// CHECK-NEXT: {{.*}}.c:85:16: note: add parentheses after the '!' to evaluate the comparison first
// CHECK-NEXT: {{.*}}.c:85:16: note: add parentheses around left hand side expression to silence this warning
// CHECK-NEXT: {{.*}}.c:85:16: error: static assertion failed due to requirement '!0 == 2': d
// CHECK-NEXT: {{.*}}.c:86:19: warning: use of logical '&&' with constant operand
// CHECK-NEXT: {{.*}}.c:86:19: note: use '&' for a bitwise operation
// CHECK-NEXT: {{.*}}.c:86:19: note: remove constant to silence this warning
// CHECK-NEXT: {{.*}}.c:86:16: error: static assertion failed due to requirement '(1 && 2) == 3': e
// CHECK-NEXT: {{.*}}.c:87:16: error: static assertion failed due to requirement '-(1 + 1) == 3': f
// CHECK-NEXT: {{.*}}.c:87:23: note: expression evaluates to '-2 == 3'
// CHECK-NEXT: {{.*}}.c:88:16: error: static assertion failed due to requirement '(_Bool)1 == 2': g
// CHECK-NEXT: {{.*}}.c:88:25: note: expression evaluates to 'true == 2'
// CHECK-NEXT: {{.*}}.c:89:16: error: static assertion failed due to requirement 'sizeof(int) * 1.5 == 3': h
// CHECK-NEXT: {{.*}}.c:89:34: note: expression evaluates to '6 == 3'
// CHECK-NEXT: {{.*}}.c:90:16: error: static assertion failed due to requirement '(1. + 2.) == 4': i
// CHECK-NEXT: {{.*}}.c:90:28: note: expression evaluates to '3 == 4'
// CHECK-NEXT: {{.*}}.c:91:16: error: static assertion failed due to requirement '(unsigned char)300 == 2': j
// CHECK-NEXT: {{.*}}.c:91:35: note: expression evaluates to '44 == 2'
// CHECK-NEXT: {{.*}}.c:92:16: error: static assertion failed due to requirement '(signed char)-1 == 2': k
// CHECK-NEXT: {{.*}}.c:92:32: note: expression evaluates to '-1 == 2'
// CHECK-NEXT: {{.*}}.c:93:16: error: static assertion failed due to requirement '(char)-1 == 2': l
// CHECK-NEXT: {{.*}}.c:93:25: note: expression evaluates to ''<FF>' (0xFF, -1) == 2'
// CHECK-NEXT: {{.*}}.c:94:16: error: static assertion failed due to requirement '(char)'a' == 2': m
// CHECK-NEXT: {{.*}}.c:94:26: note: expression evaluates to ''a' (0x61, 97) == 2'
// CHECK-NEXT: {{.*}}.c:95:16: error: static assertion failed due to requirement '(char)'\n' == 2': n
// CHECK-NEXT: {{.*}}.c:95:27: note: expression evaluates to ''\n' (0x0A, 10) == 2'
// CHECK-NEXT: {{.*}}.c:96:16: error: static assertion failed due to requirement '(char)127 == 2': o
// CHECK-NEXT: {{.*}}.c:96:26: note: expression evaluates to ''<U+007F>' (0x7F, 127) == 2'
// CHECK-NEXT: {{.*}}.c:97:16: error: static assertion failed due to requirement '(char)'\'' == 2': o2
// CHECK-NEXT: {{.*}}.c:97:27: note: expression evaluates to ''\'' (0x27, 39) == 2'
// CHECK-NEXT: {{.*}}.c:98:16: error: static assertion failed due to requirement '(long)1 + 2 == 4': p
// CHECK-NEXT: {{.*}}.c:98:28: note: expression evaluates to '3 == 4'
// CHECK-NEXT: {{.*}}.c:99:16: error: static assertion failed due to requirement '4 == (1 ? 2 : 3)': q
// CHECK-NEXT: {{.*}}.c:99:18: note: expression evaluates to '4 == 2'
// CHECK-NEXT: {{.*}}.c:100:27: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:100:16: error: static assertion failed due to requirement '2147483647 + 1 == 0': r
// CHECK-NEXT: {{.*}}.c:100:31: note: expression evaluates to '-2147483648 == 0'
// CHECK-NEXT: {{.*}}.c:101:16: error: static assertion failed due to requirement '(1 == 2) == 1': s
// CHECK-NEXT: {{.*}}.c:102:16: error: static assertion failed due to requirement '1 + 1 < 1': t
// CHECK-NEXT: {{.*}}.c:102:22: note: expression evaluates to '2 < 1'
// CHECK-NEXT: {{.*}}.c:103:16: error: static assertion failed due to requirement '0 && 1 / 0': v
// CHECK-NEXT: {{.*}}.c:104:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:104:17: note: division by zero
// CHECK-NEXT: {{.*}}.c:105:16: error: static assertion failed due to requirement '1 == (2 == 2) + 1': z
// CHECK-NEXT: {{.*}}.c:105:18: note: expression evaluates to '1 == 2'
// CHECK-NEXT: {{.*}}.c:106:16: error: static assertion failed due to requirement '0 ?: 0': gnu
// CHECK-NEXT: {{.*}}.c:108:16: error: static assertion failed due to requirement '(0 ?: 1) == 2': gnu3
// CHECK-NEXT: {{.*}}.c:108:25: note: expression evaluates to '1 == 2'
// CHECK-NEXT: {{.*}}.c:109:16: error: static assertion failed due to requirement 'sizeof (1) == 2': se
// CHECK-NEXT: {{.*}}.c:109:27: note: expression evaluates to '4 == 2'
// CHECK-NEXT: {{.*}}.c:110:30: warning: use of logical '&&' with constant operand
// CHECK-NEXT: {{.*}}.c:110:30: note: use '&' for a bitwise operation
// CHECK-NEXT: {{.*}}.c:110:30: note: remove constant to silence this warning
// CHECK-NEXT: {{.*}}.c:110:16: error: static assertion failed due to requirement '1 && (2 && 0) && 3': nested
// CHECK-NEXT: {{.*}}.c:111:16: error: static assertion failed due to requirement '1 - 1': first
// CHECK-NEXT: {{.*}}.c:113:17: error: expected ','
// CHECK-NEXT: {{.*}}.c:113:21: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:114:16: error: expected '('
// CHECK-NEXT: {{.*}}.c:115:23: error: expected ';' after '_Static_assert'
// CHECK-NEXT: {{.*}}.c:117:23: error: expected ')'
// CHECK-NEXT: {{.*}}.c:117:15: note: to match this '('
// CHECK-NEXT: {{.*}}.c:119:16: error: expected expression
// CHECK-NEXT: {{.*}}.c:121:31: warning: '_Static_assert' with no message is a C23 extension
// CHECK-NEXT: {{.*}}.c:121:30: error: static assertion failed
// CHECK-NEXT: {{^}}== -pedantic{{$}}
// CHECK-NEXT: {{.*}}.c:8:16: error: static assertion failed: boom
// CHECK-NEXT: {{.*}}.c:9:16: error: static assertion failed due to requirement '1 == 2': one is not two
// CHECK-NEXT: {{.*}}.c:10:17: warning: '_Static_assert' with no message is a C23 extension
// CHECK-NEXT: {{.*}}.c:10:16: error: static assertion failed
// CHECK-NEXT: {{.*}}.c:12:17: warning: '_Static_assert' with no message is a C23 extension
// CHECK-NEXT: {{.*}}.c:13:16: error: static assertion failed due to requirement 'sizeof(int) == 8': int is 8
// CHECK-NEXT: {{.*}}.c:13:28: note: expression evaluates to '4 == 8'
// CHECK-NEXT: {{.*}}.c:14:16: error: static assertion failed due to requirement 'sizeof(long) + 1 == 2': x
// CHECK-NEXT: {{.*}}.c:14:33: note: expression evaluates to '9 == 2'
// CHECK-NEXT: {{.*}}.c:15:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:16:19: error: expected string literal for diagnostic message in static_assert
// CHECK-NEXT: {{.*}}.c:17:19: error: expected string literal for diagnostic message in static_assert
// CHECK-NEXT: {{.*}}.c:18:41: error: invalid escape sequence '\x41' in an unevaluated string literal
// CHECK-NEXT: {{.*}}.c:19:19: warning: encoding prefix 'L' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:19:16: error: static assertion failed: wide
// CHECK-NEXT: {{.*}}.c:20:19: warning: encoding prefix 'u8' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:20:16: error: static assertion failed: utf8
// CHECK-NEXT: {{.*}}.c:21:23: warning: encoding prefix 'L' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:21:16: error: static assertion failed: ab
// CHECK-NEXT: {{.*}}.c:22:21: error: invalid escape sequence '\101' in an unevaluated string literal
// CHECK-NEXT: {{.*}}.c:23:16: error: static assertion failed: été
// CHECK-NEXT: {{.*}}.c:24:23: error: invalid escape sequence '\xc3' in an unevaluated string literal
// CHECK-NEXT: {{.*}}.c:24:27: error: invalid escape sequence '\xa9' in an unevaluated string literal
// CHECK-NEXT: {{.*}}.c:25:16: error: static assertion failed: é
// CHECK-NEXT: {{.*}}.c:26:20: error: invalid escape sequence '\x7f' in an unevaluated string literal
// CHECK-NEXT: {{.*}}.c:27:16: error: static assertion failed: bell<U+0007> <U+0008> end
// CHECK-NEXT: {{.*}}.c:28:19: warning: encoding prefix 'u' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:28:24: warning: encoding prefix 'u' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:28:16: error: static assertion failed: wx
// CHECK-NEXT: {{.*}}.c:29:19: warning: encoding prefix 'U' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:29:16: error: static assertion failed: w
// CHECK-NEXT: {{.*}}.c:30:16: error: static assertion failed: tab	here "q" \ end ' ? <U+0007>
// CHECK-NEXT: {{.*}}.c:31:16: error: static assertion failed: 
// CHECK-NEXT: {{.*}}.c:32:16: error: static assertion failed due to requirement '1 == 2': 
// CHECK-NEXT: {{.*}}.c:33:15: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:33:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:33:14: note: to match this '('
// CHECK-NEXT: {{.*}}.c:33:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:33:14: warning: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:36:16: error: static assertion failed due to requirement 'sizeof(long) == 4': a
// CHECK-NEXT: {{.*}}.c:36:26: note: expression evaluates to '8 == 4'
// CHECK-NEXT: {{.*}}.c:37:16: error: static assertion failed due to requirement 'sizeof 1 == 2': b
// CHECK-NEXT: {{.*}}.c:37:25: note: expression evaluates to '4 == 2'
// CHECK-NEXT: {{.*}}.c:38:16: error: static assertion failed due to requirement '(1 + 2) * 3 == 4': c
// CHECK-NEXT: {{.*}}.c:38:28: note: expression evaluates to '9 == 4'
// CHECK-NEXT: {{.*}}.c:39:16: error: static assertion failed due to requirement '1U == 2': d
// CHECK-NEXT: {{.*}}.c:40:16: error: static assertion failed due to requirement '1L == 2UL': e
// CHECK-NEXT: {{.*}}.c:41:16: error: static assertion failed due to requirement '-1LL == 2ULL': f
// CHECK-NEXT: {{.*}}.c:42:16: error: static assertion failed due to requirement ''a' == 2': g
// CHECK-NEXT: {{.*}}.c:43:16: error: static assertion failed due to requirement 'L'a' == 2': h
// CHECK-NEXT: {{.*}}.c:44:16: error: static assertion failed due to requirement ''\n' == 3': i
// CHECK-NEXT: {{.*}}.c:45:16: error: static assertion failed due to requirement '(int)1.5 == 2': j
// CHECK-NEXT: {{.*}}.c:45:25: note: expression evaluates to '1 == 2'
// CHECK-NEXT: {{.*}}.c:46:16: error: static assertion failed due to requirement '1 ? 0 : 1': k
// CHECK-NEXT: {{.*}}.c:47:16: error: static assertion failed due to requirement '!1': l
// CHECK-NEXT: {{.*}}.c:48:16: error: static assertion failed due to requirement '~0 == 1': m
// CHECK-NEXT: {{.*}}.c:49:16: error: static assertion failed due to requirement '1 && 0': n
// CHECK-NEXT: {{.*}}.c:50:28: warning: use of logical '&&' with constant operand
// CHECK-NEXT: {{.*}}.c:50:28: note: use '&' for a bitwise operation
// CHECK-NEXT: {{.*}}.c:50:28: note: remove constant to silence this warning
// CHECK-NEXT: {{.*}}.c:50:21: error: static assertion failed due to requirement '2 == 3': o
// CHECK-NEXT: {{.*}}.c:51:16: error: static assertion failed due to requirement '16 == 15': p
// CHECK-NEXT: {{.*}}.c:52:16: error: static assertion failed due to requirement '_Alignof(int) == 8': q
// CHECK-NEXT: {{.*}}.c:52:30: note: expression evaluates to '4 == 8'
// CHECK-NEXT: {{.*}}.c:53:16: error: static assertion failed due to requirement '__alignof(int) == 8': q2
// CHECK-NEXT: {{.*}}.c:53:33: note: expression evaluates to '4 == 8'
// CHECK-NEXT: {{.*}}.c:54:16: error: static assertion failed due to requirement '__alignof(int) == 8': q3
// CHECK-NEXT: {{.*}}.c:54:31: note: expression evaluates to '4 == 8'
// CHECK-NEXT: {{.*}}.c:55:16: error: static assertion failed due to requirement 'sizeof(int[3]) == 8': r
// CHECK-NEXT: {{.*}}.c:55:31: note: expression evaluates to '12 == 8'
// CHECK-NEXT: {{.*}}.c:56:16: error: static assertion failed due to requirement '(long)3 == 4': s
// CHECK-NEXT: {{.*}}.c:56:21: note: expression evaluates to '3 == 4'
// CHECK-NEXT: {{.*}}.c:57:16: error: static assertion failed due to requirement '1 > 2': t
// CHECK-NEXT: {{.*}}.c:58:16: error: static assertion failed due to requirement '+1 == -1': u
// CHECK-NEXT: {{.*}}.c:59:16: error: static assertion failed due to requirement '- -1 == 2': u2
// CHECK-NEXT: {{.*}}.c:60:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:60:16: error: static assertion failed due to requirement '1. == 2.': v
// CHECK-NEXT: {{.*}}.c:61:16: error: static assertion failed due to requirement '(char)1 == 2': w
// CHECK-NEXT: {{.*}}.c:61:24: note: expression evaluates to ''<U+0001>' (0x01, 1) == 2'
// CHECK-NEXT: {{.*}}.c:62:16: error: static assertion failed due to requirement 'sizeof(char *) == 1': x
// CHECK-NEXT: {{.*}}.c:62:31: note: expression evaluates to '8 == 1'
// CHECK-NEXT: {{.*}}.c:63:16: error: static assertion failed due to requirement '1 == 2 || 0': y
// CHECK-NEXT: {{.*}}.c:64:16: error: static assertion failed: z
// CHECK-NEXT: {{.*}}.c:65:16: error: static assertion failed due to requirement '1 << 2 == 3': aa
// CHECK-NEXT: {{.*}}.c:65:23: note: expression evaluates to '4 == 3'
// CHECK-NEXT: {{.*}}.c:66:17: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:66:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:66:17: error: static assertion failed due to requirement '1 , 0': bb
// CHECK-NEXT: {{.*}}.c:67:16: error: static assertion failed due to requirement '0 ? 1 : 0': cc
// CHECK-NEXT: {{.*}}.c:68:16: error: static assertion failed due to requirement 'sizeof(int) - 4': dd
// CHECK-NEXT: {{.*}}.c:68:28: note: expression evaluates to '4 - 4'
// CHECK-NEXT: {{.*}}.c:69:16: error: static assertion failed due to requirement '1 != 1': ee
// CHECK-NEXT: {{.*}}.c:70:16: error: static assertion failed due to requirement '9223372036854775807L == 1': ff
// CHECK-NEXT: {{.*}}.c:71:16: error: static assertion failed due to requirement '2147483648L == 1': gg
// CHECK-NEXT: {{.*}}.c:72:16: error: static assertion failed due to requirement ''\x00' == 1': hh
// CHECK-NEXT: {{.*}}.c:73:16: error: static assertion failed due to requirement 'u'x' == 1': ii
// CHECK-NEXT: {{.*}}.c:74:16: warning: multi-character character constant
// CHECK-NEXT: {{.*}}.c:74:16: error: static assertion failed due to requirement ''\u6162' == 1': jj
// CHECK-NEXT: {{.*}}.c:75:16: error: static assertion failed due to requirement '1 == (_Bool)2 + 1': kk
// CHECK-NEXT: {{.*}}.c:75:18: note: expression evaluates to '1 == 2'
// CHECK-NEXT: {{.*}}.c:76:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:76:16: error: static assertion failed due to requirement '1.5F == 2.25': ll
// CHECK-NEXT: {{.*}}.c:77:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:77:16: error: static assertion failed due to requirement '1.5L == 2.25': mm
// CHECK-NEXT: {{.*}}.c:78:16: error: static assertion failed due to requirement ''\x00'': c
// CHECK-NEXT: {{.*}}.c:79:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:79:16: error: static assertion failed due to requirement '0.': d
// CHECK-NEXT: {{.*}}.c:80:18: error: static assertion failed due to requirement '1 == 2': e
// CHECK-NEXT: {{.*}}.c:81:16: error: static assertion failed: f
// CHECK-NEXT: {{.*}}.c:82:16: error: static assertion failed due to requirement '(1 < 2) == 2': a
// CHECK-NEXT: {{.*}}.c:83:16: error: static assertion failed due to requirement '(1 ? 2 : 3) == 4': b
// CHECK-NEXT: {{.*}}.c:83:28: note: expression evaluates to '2 == 4'
// CHECK-NEXT: {{.*}}.c:84:17: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:84:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:84:16: error: static assertion failed due to requirement '(1 , 2) == 3': c
// CHECK-NEXT: {{.*}}.c:85:16: warning: logical not is only applied to the left hand side of this comparison
// CHECK-NEXT: {{.*}}.c:85:16: note: add parentheses after the '!' to evaluate the comparison first
// CHECK-NEXT: {{.*}}.c:85:16: note: add parentheses around left hand side expression to silence this warning
// CHECK-NEXT: {{.*}}.c:85:16: error: static assertion failed due to requirement '!0 == 2': d
// CHECK-NEXT: {{.*}}.c:86:19: warning: use of logical '&&' with constant operand
// CHECK-NEXT: {{.*}}.c:86:19: note: use '&' for a bitwise operation
// CHECK-NEXT: {{.*}}.c:86:19: note: remove constant to silence this warning
// CHECK-NEXT: {{.*}}.c:86:16: error: static assertion failed due to requirement '(1 && 2) == 3': e
// CHECK-NEXT: {{.*}}.c:87:16: error: static assertion failed due to requirement '-(1 + 1) == 3': f
// CHECK-NEXT: {{.*}}.c:87:23: note: expression evaluates to '-2 == 3'
// CHECK-NEXT: {{.*}}.c:88:16: error: static assertion failed due to requirement '(_Bool)1 == 2': g
// CHECK-NEXT: {{.*}}.c:88:25: note: expression evaluates to 'true == 2'
// CHECK-NEXT: {{.*}}.c:89:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:89:16: error: static assertion failed due to requirement 'sizeof(int) * 1.5 == 3': h
// CHECK-NEXT: {{.*}}.c:89:34: note: expression evaluates to '6 == 3'
// CHECK-NEXT: {{.*}}.c:90:16: warning: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:90:16: error: static assertion failed due to requirement '(1. + 2.) == 4': i
// CHECK-NEXT: {{.*}}.c:90:28: note: expression evaluates to '3 == 4'
// CHECK-NEXT: {{.*}}.c:91:16: error: static assertion failed due to requirement '(unsigned char)300 == 2': j
// CHECK-NEXT: {{.*}}.c:91:35: note: expression evaluates to '44 == 2'
// CHECK-NEXT: {{.*}}.c:92:16: error: static assertion failed due to requirement '(signed char)-1 == 2': k
// CHECK-NEXT: {{.*}}.c:92:32: note: expression evaluates to '-1 == 2'
// CHECK-NEXT: {{.*}}.c:93:16: error: static assertion failed due to requirement '(char)-1 == 2': l
// CHECK-NEXT: {{.*}}.c:93:25: note: expression evaluates to ''<FF>' (0xFF, -1) == 2'
// CHECK-NEXT: {{.*}}.c:94:16: error: static assertion failed due to requirement '(char)'a' == 2': m
// CHECK-NEXT: {{.*}}.c:94:26: note: expression evaluates to ''a' (0x61, 97) == 2'
// CHECK-NEXT: {{.*}}.c:95:16: error: static assertion failed due to requirement '(char)'\n' == 2': n
// CHECK-NEXT: {{.*}}.c:95:27: note: expression evaluates to ''\n' (0x0A, 10) == 2'
// CHECK-NEXT: {{.*}}.c:96:16: error: static assertion failed due to requirement '(char)127 == 2': o
// CHECK-NEXT: {{.*}}.c:96:26: note: expression evaluates to ''<U+007F>' (0x7F, 127) == 2'
// CHECK-NEXT: {{.*}}.c:97:16: error: static assertion failed due to requirement '(char)'\'' == 2': o2
// CHECK-NEXT: {{.*}}.c:97:27: note: expression evaluates to ''\'' (0x27, 39) == 2'
// CHECK-NEXT: {{.*}}.c:98:16: error: static assertion failed due to requirement '(long)1 + 2 == 4': p
// CHECK-NEXT: {{.*}}.c:98:28: note: expression evaluates to '3 == 4'
// CHECK-NEXT: {{.*}}.c:99:16: error: static assertion failed due to requirement '4 == (1 ? 2 : 3)': q
// CHECK-NEXT: {{.*}}.c:99:18: note: expression evaluates to '4 == 2'
// CHECK-NEXT: {{.*}}.c:100:27: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:100:16: error: static assertion failed due to requirement '2147483647 + 1 == 0': r
// CHECK-NEXT: {{.*}}.c:100:31: note: expression evaluates to '-2147483648 == 0'
// CHECK-NEXT: {{.*}}.c:101:16: error: static assertion failed due to requirement '(1 == 2) == 1': s
// CHECK-NEXT: {{.*}}.c:102:16: error: static assertion failed due to requirement '1 + 1 < 1': t
// CHECK-NEXT: {{.*}}.c:102:22: note: expression evaluates to '2 < 1'
// CHECK-NEXT: {{.*}}.c:103:16: error: static assertion failed due to requirement '0 && 1 / 0': v
// CHECK-NEXT: {{.*}}.c:104:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:104:17: note: division by zero
// CHECK-NEXT: {{.*}}.c:105:16: error: static assertion failed due to requirement '1 == (2 == 2) + 1': z
// CHECK-NEXT: {{.*}}.c:105:18: note: expression evaluates to '1 == 2'
// CHECK-NEXT: {{.*}}.c:106:19: warning: use of GNU ?: conditional expression extension, omitting middle operand
// CHECK-NEXT: {{.*}}.c:106:16: error: static assertion failed due to requirement '0 ?: 0': gnu
// CHECK-NEXT: {{.*}}.c:107:19: warning: use of GNU ?: conditional expression extension, omitting middle operand
// CHECK-NEXT: {{.*}}.c:108:20: warning: use of GNU ?: conditional expression extension, omitting middle operand
// CHECK-NEXT: {{.*}}.c:108:16: error: static assertion failed due to requirement '(0 ?: 1) == 2': gnu3
// CHECK-NEXT: {{.*}}.c:108:25: note: expression evaluates to '1 == 2'
// CHECK-NEXT: {{.*}}.c:109:16: error: static assertion failed due to requirement 'sizeof (1) == 2': se
// CHECK-NEXT: {{.*}}.c:109:27: note: expression evaluates to '4 == 2'
// CHECK-NEXT: {{.*}}.c:110:30: warning: use of logical '&&' with constant operand
// CHECK-NEXT: {{.*}}.c:110:30: note: use '&' for a bitwise operation
// CHECK-NEXT: {{.*}}.c:110:30: note: remove constant to silence this warning
// CHECK-NEXT: {{.*}}.c:110:16: error: static assertion failed due to requirement '1 && (2 && 0) && 3': nested
// CHECK-NEXT: {{.*}}.c:111:16: error: static assertion failed due to requirement '1 - 1': first
// CHECK-NEXT: {{.*}}.c:113:17: error: expected ','
// CHECK-NEXT: {{.*}}.c:113:21: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:114:16: error: expected '('
// CHECK-NEXT: {{.*}}.c:115:23: error: expected ';' after '_Static_assert'
// CHECK-NEXT: {{.*}}.c:117:23: error: expected ')'
// CHECK-NEXT: {{.*}}.c:117:15: note: to match this '('
// CHECK-NEXT: {{.*}}.c:119:16: error: expected expression
// CHECK-NEXT: {{.*}}.c:121:31: warning: '_Static_assert' with no message is a C23 extension
// CHECK-NEXT: {{.*}}.c:121:30: error: static assertion failed
// CHECK-NEXT: {{^}}== -pedantic-errors{{$}}
// CHECK-NEXT: {{.*}}.c:8:16: error: static assertion failed: boom
// CHECK-NEXT: {{.*}}.c:9:16: error: static assertion failed due to requirement '1 == 2': one is not two
// CHECK-NEXT: {{.*}}.c:10:17: error: '_Static_assert' with no message is a C23 extension
// CHECK-NEXT: {{.*}}.c:10:16: error: static assertion failed
// CHECK-NEXT: {{.*}}.c:12:17: error: '_Static_assert' with no message is a C23 extension
// CHECK-NEXT: {{.*}}.c:13:16: error: static assertion failed due to requirement 'sizeof(int) == 8': int is 8
// CHECK-NEXT: {{.*}}.c:13:28: note: expression evaluates to '4 == 8'
// CHECK-NEXT: {{.*}}.c:14:16: error: static assertion failed due to requirement 'sizeof(long) + 1 == 2': x
// CHECK-NEXT: {{.*}}.c:14:33: note: expression evaluates to '9 == 2'
// CHECK-NEXT: {{.*}}.c:15:16: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:16:19: error: expected string literal for diagnostic message in static_assert
// CHECK-NEXT: {{.*}}.c:17:19: error: expected string literal for diagnostic message in static_assert
// CHECK-NEXT: {{.*}}.c:18:41: error: invalid escape sequence '\x41' in an unevaluated string literal
// CHECK-NEXT: {{.*}}.c:19:19: warning: encoding prefix 'L' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:19:16: error: static assertion failed: wide
// CHECK-NEXT: {{.*}}.c:20:19: warning: encoding prefix 'u8' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:20:16: error: static assertion failed: utf8
// CHECK-NEXT: {{.*}}.c:21:23: warning: encoding prefix 'L' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:21:16: error: static assertion failed: ab
// CHECK-NEXT: {{.*}}.c:22:21: error: invalid escape sequence '\101' in an unevaluated string literal
// CHECK-NEXT: {{.*}}.c:23:16: error: static assertion failed: été
// CHECK-NEXT: {{.*}}.c:24:23: error: invalid escape sequence '\xc3' in an unevaluated string literal
// CHECK-NEXT: {{.*}}.c:24:27: error: invalid escape sequence '\xa9' in an unevaluated string literal
// CHECK-NEXT: {{.*}}.c:25:16: error: static assertion failed: é
// CHECK-NEXT: {{.*}}.c:26:20: error: invalid escape sequence '\x7f' in an unevaluated string literal
// CHECK-NEXT: {{.*}}.c:27:16: error: static assertion failed: bell<U+0007> <U+0008> end
// CHECK-NEXT: {{.*}}.c:28:19: warning: encoding prefix 'u' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:28:24: warning: encoding prefix 'u' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:28:16: error: static assertion failed: wx
// CHECK-NEXT: {{.*}}.c:29:19: warning: encoding prefix 'U' on an unevaluated string literal has no effect
// CHECK-NEXT: {{.*}}.c:29:16: error: static assertion failed: w
// CHECK-NEXT: {{.*}}.c:30:16: error: static assertion failed: tab	here "q" \ end ' ? <U+0007>
// CHECK-NEXT: {{.*}}.c:31:16: error: static assertion failed: 
// CHECK-NEXT: {{.*}}.c:32:16: error: static assertion failed due to requirement '1 == 2': 
// CHECK-NEXT: {{.*}}.c:33:15: error: expected parameter declarator
// CHECK-NEXT: {{.*}}.c:33:15: error: expected ')'
// CHECK-NEXT: {{.*}}.c:33:14: note: to match this '('
// CHECK-NEXT: {{.*}}.c:33:1: error: type specifier missing, defaults to 'int'; ISO C99 and later do not support implicit int
// CHECK-NEXT: {{.*}}.c:33:14: error: a function declaration without a prototype is deprecated in all versions of C
// CHECK-NEXT: {{.*}}.c:36:16: error: static assertion failed due to requirement 'sizeof(long) == 4': a
// CHECK-NEXT: {{.*}}.c:36:26: note: expression evaluates to '8 == 4'
// CHECK-NEXT: {{.*}}.c:37:16: error: static assertion failed due to requirement 'sizeof 1 == 2': b
// CHECK-NEXT: {{.*}}.c:37:25: note: expression evaluates to '4 == 2'
// CHECK-NEXT: {{.*}}.c:38:16: error: static assertion failed due to requirement '(1 + 2) * 3 == 4': c
// CHECK-NEXT: {{.*}}.c:38:28: note: expression evaluates to '9 == 4'
// CHECK-NEXT: {{.*}}.c:39:16: error: static assertion failed due to requirement '1U == 2': d
// CHECK-NEXT: {{.*}}.c:40:16: error: static assertion failed due to requirement '1L == 2UL': e
// CHECK-NEXT: {{.*}}.c:41:16: error: static assertion failed due to requirement '-1LL == 2ULL': f
// CHECK-NEXT: {{.*}}.c:42:16: error: static assertion failed due to requirement ''a' == 2': g
// CHECK-NEXT: {{.*}}.c:43:16: error: static assertion failed due to requirement 'L'a' == 2': h
// CHECK-NEXT: {{.*}}.c:44:16: error: static assertion failed due to requirement ''\n' == 3': i
// CHECK-NEXT: {{.*}}.c:45:16: error: static assertion failed due to requirement '(int)1.5 == 2': j
// CHECK-NEXT: {{.*}}.c:45:25: note: expression evaluates to '1 == 2'
// CHECK-NEXT: {{.*}}.c:46:16: error: static assertion failed due to requirement '1 ? 0 : 1': k
// CHECK-NEXT: {{.*}}.c:47:16: error: static assertion failed due to requirement '!1': l
// CHECK-NEXT: {{.*}}.c:48:16: error: static assertion failed due to requirement '~0 == 1': m
// CHECK-NEXT: {{.*}}.c:49:16: error: static assertion failed due to requirement '1 && 0': n
// CHECK-NEXT: {{.*}}.c:50:28: warning: use of logical '&&' with constant operand
// CHECK-NEXT: {{.*}}.c:50:28: note: use '&' for a bitwise operation
// CHECK-NEXT: {{.*}}.c:50:28: note: remove constant to silence this warning
// CHECK-NEXT: {{.*}}.c:50:21: error: static assertion failed due to requirement '2 == 3': o
// CHECK-NEXT: {{.*}}.c:51:16: error: static assertion failed due to requirement '16 == 15': p
// CHECK-NEXT: {{.*}}.c:52:16: error: static assertion failed due to requirement '_Alignof(int) == 8': q
// CHECK-NEXT: {{.*}}.c:52:30: note: expression evaluates to '4 == 8'
// CHECK-NEXT: {{.*}}.c:53:16: error: static assertion failed due to requirement '__alignof(int) == 8': q2
// CHECK-NEXT: {{.*}}.c:53:33: note: expression evaluates to '4 == 8'
// CHECK-NEXT: {{.*}}.c:54:16: error: static assertion failed due to requirement '__alignof(int) == 8': q3
// CHECK-NEXT: {{.*}}.c:54:31: note: expression evaluates to '4 == 8'
// CHECK-NEXT: {{.*}}.c:55:16: error: static assertion failed due to requirement 'sizeof(int[3]) == 8': r
// CHECK-NEXT: {{.*}}.c:55:31: note: expression evaluates to '12 == 8'
// CHECK-NEXT: {{.*}}.c:56:16: error: static assertion failed due to requirement '(long)3 == 4': s
// CHECK-NEXT: {{.*}}.c:56:21: note: expression evaluates to '3 == 4'
// CHECK-NEXT: {{.*}}.c:57:16: error: static assertion failed due to requirement '1 > 2': t
// CHECK-NEXT: {{.*}}.c:58:16: error: static assertion failed due to requirement '+1 == -1': u
// CHECK-NEXT: {{.*}}.c:59:16: error: static assertion failed due to requirement '- -1 == 2': u2
// CHECK-NEXT: {{.*}}.c:60:16: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:60:16: error: static assertion failed due to requirement '1. == 2.': v
// CHECK-NEXT: {{.*}}.c:61:16: error: static assertion failed due to requirement '(char)1 == 2': w
// CHECK-NEXT: {{.*}}.c:61:24: note: expression evaluates to ''<U+0001>' (0x01, 1) == 2'
// CHECK-NEXT: {{.*}}.c:62:16: error: static assertion failed due to requirement 'sizeof(char *) == 1': x
// CHECK-NEXT: {{.*}}.c:62:31: note: expression evaluates to '8 == 1'
// CHECK-NEXT: {{.*}}.c:63:16: error: static assertion failed due to requirement '1 == 2 || 0': y
// CHECK-NEXT: {{.*}}.c:64:16: error: static assertion failed: z
// CHECK-NEXT: {{.*}}.c:65:16: error: static assertion failed due to requirement '1 << 2 == 3': aa
// CHECK-NEXT: {{.*}}.c:65:23: note: expression evaluates to '4 == 3'
// CHECK-NEXT: {{.*}}.c:66:17: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:66:16: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:66:17: error: static assertion failed due to requirement '1 , 0': bb
// CHECK-NEXT: {{.*}}.c:67:16: error: static assertion failed due to requirement '0 ? 1 : 0': cc
// CHECK-NEXT: {{.*}}.c:68:16: error: static assertion failed due to requirement 'sizeof(int) - 4': dd
// CHECK-NEXT: {{.*}}.c:68:28: note: expression evaluates to '4 - 4'
// CHECK-NEXT: {{.*}}.c:69:16: error: static assertion failed due to requirement '1 != 1': ee
// CHECK-NEXT: {{.*}}.c:70:16: error: static assertion failed due to requirement '9223372036854775807L == 1': ff
// CHECK-NEXT: {{.*}}.c:71:16: error: static assertion failed due to requirement '2147483648L == 1': gg
// CHECK-NEXT: {{.*}}.c:72:16: error: static assertion failed due to requirement ''\x00' == 1': hh
// CHECK-NEXT: {{.*}}.c:73:16: error: static assertion failed due to requirement 'u'x' == 1': ii
// CHECK-NEXT: {{.*}}.c:74:16: warning: multi-character character constant
// CHECK-NEXT: {{.*}}.c:74:16: error: static assertion failed due to requirement ''\u6162' == 1': jj
// CHECK-NEXT: {{.*}}.c:75:16: error: static assertion failed due to requirement '1 == (_Bool)2 + 1': kk
// CHECK-NEXT: {{.*}}.c:75:18: note: expression evaluates to '1 == 2'
// CHECK-NEXT: {{.*}}.c:76:16: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:76:16: error: static assertion failed due to requirement '1.5F == 2.25': ll
// CHECK-NEXT: {{.*}}.c:77:16: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:77:16: error: static assertion failed due to requirement '1.5L == 2.25': mm
// CHECK-NEXT: {{.*}}.c:78:16: error: static assertion failed due to requirement ''\x00'': c
// CHECK-NEXT: {{.*}}.c:79:16: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:79:16: error: static assertion failed due to requirement '0.': d
// CHECK-NEXT: {{.*}}.c:80:18: error: static assertion failed due to requirement '1 == 2': e
// CHECK-NEXT: {{.*}}.c:81:16: error: static assertion failed: f
// CHECK-NEXT: {{.*}}.c:82:16: error: static assertion failed due to requirement '(1 < 2) == 2': a
// CHECK-NEXT: {{.*}}.c:83:16: error: static assertion failed due to requirement '(1 ? 2 : 3) == 4': b
// CHECK-NEXT: {{.*}}.c:83:28: note: expression evaluates to '2 == 4'
// CHECK-NEXT: {{.*}}.c:84:17: warning: left operand of comma operator has no effect
// CHECK-NEXT: {{.*}}.c:84:16: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:84:16: error: static assertion failed due to requirement '(1 , 2) == 3': c
// CHECK-NEXT: {{.*}}.c:85:16: warning: logical not is only applied to the left hand side of this comparison
// CHECK-NEXT: {{.*}}.c:85:16: note: add parentheses after the '!' to evaluate the comparison first
// CHECK-NEXT: {{.*}}.c:85:16: note: add parentheses around left hand side expression to silence this warning
// CHECK-NEXT: {{.*}}.c:85:16: error: static assertion failed due to requirement '!0 == 2': d
// CHECK-NEXT: {{.*}}.c:86:19: warning: use of logical '&&' with constant operand
// CHECK-NEXT: {{.*}}.c:86:19: note: use '&' for a bitwise operation
// CHECK-NEXT: {{.*}}.c:86:19: note: remove constant to silence this warning
// CHECK-NEXT: {{.*}}.c:86:16: error: static assertion failed due to requirement '(1 && 2) == 3': e
// CHECK-NEXT: {{.*}}.c:87:16: error: static assertion failed due to requirement '-(1 + 1) == 3': f
// CHECK-NEXT: {{.*}}.c:87:23: note: expression evaluates to '-2 == 3'
// CHECK-NEXT: {{.*}}.c:88:16: error: static assertion failed due to requirement '(_Bool)1 == 2': g
// CHECK-NEXT: {{.*}}.c:88:25: note: expression evaluates to 'true == 2'
// CHECK-NEXT: {{.*}}.c:89:16: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:89:16: error: static assertion failed due to requirement 'sizeof(int) * 1.5 == 3': h
// CHECK-NEXT: {{.*}}.c:89:34: note: expression evaluates to '6 == 3'
// CHECK-NEXT: {{.*}}.c:90:16: error: expression is not an integer constant expression; folding it to a constant is a GNU extension
// CHECK-NEXT: {{.*}}.c:90:16: error: static assertion failed due to requirement '(1. + 2.) == 4': i
// CHECK-NEXT: {{.*}}.c:90:28: note: expression evaluates to '3 == 4'
// CHECK-NEXT: {{.*}}.c:91:16: error: static assertion failed due to requirement '(unsigned char)300 == 2': j
// CHECK-NEXT: {{.*}}.c:91:35: note: expression evaluates to '44 == 2'
// CHECK-NEXT: {{.*}}.c:92:16: error: static assertion failed due to requirement '(signed char)-1 == 2': k
// CHECK-NEXT: {{.*}}.c:92:32: note: expression evaluates to '-1 == 2'
// CHECK-NEXT: {{.*}}.c:93:16: error: static assertion failed due to requirement '(char)-1 == 2': l
// CHECK-NEXT: {{.*}}.c:93:25: note: expression evaluates to ''<FF>' (0xFF, -1) == 2'
// CHECK-NEXT: {{.*}}.c:94:16: error: static assertion failed due to requirement '(char)'a' == 2': m
// CHECK-NEXT: {{.*}}.c:94:26: note: expression evaluates to ''a' (0x61, 97) == 2'
// CHECK-NEXT: {{.*}}.c:95:16: error: static assertion failed due to requirement '(char)'\n' == 2': n
// CHECK-NEXT: {{.*}}.c:95:27: note: expression evaluates to ''\n' (0x0A, 10) == 2'
// CHECK-NEXT: {{.*}}.c:96:16: error: static assertion failed due to requirement '(char)127 == 2': o
// CHECK-NEXT: {{.*}}.c:96:26: note: expression evaluates to ''<U+007F>' (0x7F, 127) == 2'
// CHECK-NEXT: {{.*}}.c:97:16: error: static assertion failed due to requirement '(char)'\'' == 2': o2
// CHECK-NEXT: {{.*}}.c:97:27: note: expression evaluates to ''\'' (0x27, 39) == 2'
// CHECK-NEXT: {{.*}}.c:98:16: error: static assertion failed due to requirement '(long)1 + 2 == 4': p
// CHECK-NEXT: {{.*}}.c:98:28: note: expression evaluates to '3 == 4'
// CHECK-NEXT: {{.*}}.c:99:16: error: static assertion failed due to requirement '4 == (1 ? 2 : 3)': q
// CHECK-NEXT: {{.*}}.c:99:18: note: expression evaluates to '4 == 2'
// CHECK-NEXT: {{.*}}.c:100:27: warning: overflow in expression; result is -2147483648 with type 'int'
// CHECK-NEXT: {{.*}}.c:100:16: error: static assertion failed due to requirement '2147483647 + 1 == 0': r
// CHECK-NEXT: {{.*}}.c:100:31: note: expression evaluates to '-2147483648 == 0'
// CHECK-NEXT: {{.*}}.c:101:16: error: static assertion failed due to requirement '(1 == 2) == 1': s
// CHECK-NEXT: {{.*}}.c:102:16: error: static assertion failed due to requirement '1 + 1 < 1': t
// CHECK-NEXT: {{.*}}.c:102:22: note: expression evaluates to '2 < 1'
// CHECK-NEXT: {{.*}}.c:103:16: error: static assertion failed due to requirement '0 && 1 / 0': v
// CHECK-NEXT: {{.*}}.c:104:16: error: static assertion expression is not an integral constant expression
// CHECK-NEXT: {{.*}}.c:104:17: note: division by zero
// CHECK-NEXT: {{.*}}.c:105:16: error: static assertion failed due to requirement '1 == (2 == 2) + 1': z
// CHECK-NEXT: {{.*}}.c:105:18: note: expression evaluates to '1 == 2'
// CHECK-NEXT: {{.*}}.c:106:19: error: use of GNU ?: conditional expression extension, omitting middle operand
// CHECK-NEXT: {{.*}}.c:106:16: error: static assertion failed due to requirement '0 ?: 0': gnu
// CHECK-NEXT: {{.*}}.c:107:19: error: use of GNU ?: conditional expression extension, omitting middle operand
// CHECK-NEXT: {{.*}}.c:108:20: error: use of GNU ?: conditional expression extension, omitting middle operand
// CHECK-NEXT: {{.*}}.c:108:16: error: static assertion failed due to requirement '(0 ?: 1) == 2': gnu3
// CHECK-NEXT: {{.*}}.c:108:25: note: expression evaluates to '1 == 2'
// CHECK-NEXT: {{.*}}.c:109:16: error: static assertion failed due to requirement 'sizeof (1) == 2': se
// CHECK-NEXT: {{.*}}.c:109:27: note: expression evaluates to '4 == 2'
// CHECK-NEXT: {{.*}}.c:110:30: warning: use of logical '&&' with constant operand
// CHECK-NEXT: {{.*}}.c:110:30: note: use '&' for a bitwise operation
// CHECK-NEXT: {{.*}}.c:110:30: note: remove constant to silence this warning
// CHECK-NEXT: {{.*}}.c:110:16: error: static assertion failed due to requirement '1 && (2 && 0) && 3': nested
// CHECK-NEXT: {{.*}}.c:111:16: error: static assertion failed due to requirement '1 - 1': first
// CHECK-NEXT: {{.*}}.c:113:17: error: expected ','
// CHECK-NEXT: {{.*}}.c:113:21: error: expected identifier or '('
// CHECK-NEXT: {{.*}}.c:114:16: error: expected '('
// CHECK-NEXT: {{.*}}.c:115:23: error: expected ';' after '_Static_assert'
// CHECK-NEXT: {{.*}}.c:117:23: error: expected ')'
// CHECK-NEXT: {{.*}}.c:117:15: note: to match this '('
// CHECK-NEXT: {{.*}}.c:119:16: error: expected expression
// CHECK-NEXT: {{.*}}.c:121:31: error: '_Static_assert' with no message is a C23 extension
// CHECK-NEXT: {{.*}}.c:121:30: error: static assertion failed
// CHECK-NEXT: {{^}}END{{$}}
