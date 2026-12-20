// RUN: { c() { echo "== $1 x86_64-linux-gnu"; %subc -Xsubc-token-stream -c --target=x86_64-linux-gnu -DCASE=$1 %s 2>&1; echo "status=$?"; echo "== $1 arm64-apple-macos"; %subc -Xsubc-token-stream -c --target=arm64-apple-macos -nostdinc -isysroot %S/Inputs/macos-bare-sdk -DCASE=$1 %s 2>&1; echo "status=$?"; }; echo BEGIN; c 1; c 2; c 3; c 4; c 5; c 6; c 7; c 8; c 9; echo END; } | %filecheck %s

// -c decodes every string literal and character constant, with the target's wchar_t for L.
// clang-format off

// CHECK: {{^}}BEGIN{{$}}
// The string literals are separated, since literals with different prefixes cannot be joined.
#if CASE == 1
u"a"; U"b"; L"c"; u8"d"; u'e' U'f' L'g' 'h'
#endif
// CHECK-NEXT: {{^}}== 1 x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== 1 arm64-apple-macos{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

#if CASE == 2
u'ab'
#endif
// CHECK-NEXT: {{^}}== 2 x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}literal-decode.check.c:[[@LINE-3]]:1: error: Unicode character literals may not contain multiple characters
// CHECK-NEXT: {{^}}u'ab'{{$}}
// CHECK-NEXT: {{^}}^~~~~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== 2 arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}literal-decode.check.c:[[@LINE-8]]:1: error: Unicode character literals may not contain multiple characters
// CHECK-NEXT: {{^}}u'ab'{{$}}
// CHECK-NEXT: {{^}}^~~~~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

#if CASE == 3
L"\x100000000"
#endif
// CHECK-NEXT: {{^}}== 3 x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}literal-decode.check.c:[[@LINE-3]]:3: error: hex escape sequence out of range in string literal
// CHECK-NEXT: {{^}}L"\x100000000"{{$}}
// CHECK-NEXT: {{^}}  ^~~~~~~~~~~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== 3 arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}literal-decode.check.c:[[@LINE-8]]:3: error: hex escape sequence out of range in string literal
// CHECK-NEXT: {{^}}L"\x100000000"{{$}}
// CHECK-NEXT: {{^}}  ^~~~~~~~~~~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

#if CASE == 4
u"\x10000"
#endif
// CHECK-NEXT: {{^}}== 4 x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}literal-decode.check.c:[[@LINE-3]]:3: error: hex escape sequence out of range in string literal
// CHECK-NEXT: {{^}}u"\x10000"{{$}}
// CHECK-NEXT: {{^}}  ^~~~~~~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== 4 arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}literal-decode.check.c:[[@LINE-8]]:3: error: hex escape sequence out of range in string literal
// CHECK-NEXT: {{^}}u"\x10000"{{$}}
// CHECK-NEXT: {{^}}  ^~~~~~~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

#if CASE == 5
u'😀'
#endif
// CHECK-NEXT: {{^}}== 5 x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}literal-decode.check.c:[[@LINE-3]]:1: error: character too large for enclosing character literal type
// CHECK-NEXT: {{^}}u'😀'{{$}}
// CHECK-NEXT: {{^}}^~~~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== 5 arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}literal-decode.check.c:[[@LINE-8]]:1: error: character too large for enclosing character literal type
// CHECK-NEXT: {{^}}u'😀'{{$}}
// CHECK-NEXT: {{^}}^~~~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

#if CASE == 6
'\q'
#endif
// CHECK-NEXT: {{^}}== 6 x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}literal-decode.check.c:[[@LINE-3]]:2: error: unknown escape sequence '\q' in character constant
// CHECK-NEXT: {{^}}'\q'{{$}}
// CHECK-NEXT: {{^}} ^~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== 6 arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}literal-decode.check.c:[[@LINE-8]]:2: error: unknown escape sequence '\q' in character constant
// CHECK-NEXT: {{^}}'\q'{{$}}
// CHECK-NEXT: {{^}} ^~{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

#if CASE == 7
u"abc
#endif
// CHECK-NEXT: {{^}}== 7 x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}literal-decode.check.c:[[@LINE-3]]:6: error: unterminated string literal
// CHECK-NEXT: {{^}}u"abc{{$}}
// CHECK-NEXT: {{^}}     ^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}== 7 arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}literal-decode.check.c:[[@LINE-8]]:6: error: unterminated string literal
// CHECK-NEXT: {{^}}u"abc{{$}}
// CHECK-NEXT: {{^}}     ^{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// A multi-character ordinary character constant is a warning.
#if CASE == 8
'ab'
#endif
// CHECK-NEXT: {{^}}== 8 x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{.*}}literal-decode.check.c:[[@LINE-3]]:1: warning: multi-character character constant
// CHECK-NEXT: {{^}}'ab'{{$}}
// CHECK-NEXT: {{^}}^~~~{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== 8 arm64-apple-macos{{$}}
// CHECK-NEXT: {{.*}}literal-decode.check.c:[[@LINE-8]]:1: warning: multi-character character constant
// CHECK-NEXT: {{^}}'ab'{{$}}
// CHECK-NEXT: {{^}}^~~~{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}

// wchar_t has 4 bytes on both targets.
#if CASE == 9
L"\x10000" L'😀' L'\xffffffff'
#endif
// CHECK-NEXT: {{^}}== 9 x86_64-linux-gnu{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}== 9 arm64-apple-macos{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
