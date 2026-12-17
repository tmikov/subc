// RUN: { echo BEGIN; %subc -nostdinc -E -dM -undef %s; echo END; echo "x86_64 $(( $(%subc -nostdinc -E -dM --target=x86_64-linux-gnu /dev/null | wc -l) - $(%subc -nostdinc -E -dM -undef --target=x86_64-linux-gnu /dev/null | wc -l) ))"; %subc -nostdinc -E -dM --target=x86_64-linux-gnu /dev/null | grep -x -e '#define __x86_64__ 1' -e '#define __SIZE_TYPE__ long unsigned int'; echo "aarch64 $(( $(%subc -nostdinc -E -dM --target=aarch64-linux-gnu /dev/null | wc -l) - $(%subc -nostdinc -E -dM -undef --target=aarch64-linux-gnu /dev/null | wc -l) ))"; %subc -nostdinc -E -dM --target=aarch64-linux-gnu /dev/null | grep -x -e '#define __aarch64__ 1' -e '#define __CHAR_UNSIGNED__ 1'; echo REDEFINED; %subc -nostdinc -E -dM -undef -U__LINE__ -D__LINE__=myline /dev/null 2>/dev/null | grep LINE; echo STDOUT; echo "$(( $(%subc -nostdinc -E -dM -undef --debug %s 2>/dev/null | wc -l) )) $(( $(%subc -nostdinc -E -dM -undef --debug %s 2>/dev/null | grep -c '^#define ') ))"; echo STDERR; %subc -nostdinc -E -dM -undef --debug %s 2>&1 >/dev/null; echo ERROR; %subc -nostdinc -E -dM -undef %S/Inputs/dM/error.c 2>/dev/null; echo "status=$?"; echo FATAL; %subc -nostdinc -E -dM -undef %S/Inputs/dM/fatal.c 2>/dev/null; echo "status=$?"; echo END; } | %filecheck %s

// -dM prints a #define line for every macro defined at the end of the input, sorted by name in
// byte order, in the form Clang prints, instead of the preprocessed text. __FILE__, __LINE__,
// __DATE__ and __TIME__ are not listed while they have their predefined meaning.
#define A 1
#define E
#define F0() x
#define F1(a,b) a+b
#define F2( a , b )   a   +  /* c */ b
#define V0(a, ...) a __VA_ARGS__
#define V1(...) __VA_ARGS__
#define G0(x...) x
#define G1(a, x...) a, ## x
#define S0(x) #x
#define S1(x) # x
#define C0(a,b) a##b
#define C1(a,b) a ## b
#define STR "a  b" 'c'
#define X a\
b c\
 d
#define Y a /* m
 l */ b
#define Z(x) %:x x%:%:x

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}#define A 1{{$}}
// CHECK-NEXT: {{^}}#define C0(a,b) a##b{{$}}
// CHECK-NEXT: {{^}}#define C1(a,b) a ## b{{$}}
// CHECK-NEXT: {{^}}#define E {{$}}
// CHECK-NEXT: {{^}}#define F0() x{{$}}
// CHECK-NEXT: {{^}}#define F1(a,b) a+b{{$}}
// CHECK-NEXT: {{^}}#define F2(a,b) a + b{{$}}
// CHECK-NEXT: {{^}}#define G0(x...) x{{$}}
// CHECK-NEXT: {{^}}#define G1(a,x...) a, ## x{{$}}
// CHECK-NEXT: {{^}}#define S0(x) #x{{$}}
// CHECK-NEXT: {{^}}#define S1(x) # x{{$}}
// CHECK-NEXT: {{^}}#define STR "a  b" 'c'{{$}}
// CHECK-NEXT: {{^}}#define V0(a,...) a __VA_ARGS__{{$}}
// CHECK-NEXT: {{^}}#define V1(...) __VA_ARGS__{{$}}
// CHECK-NEXT: {{^}}#define X ab c d{{$}}
// CHECK-NEXT: {{^}}#define Y a b{{$}}
// CHECK-NEXT: {{^}}#define Z(x) %:x x%:%:x{{$}}
// CHECK-NEXT: {{^}}#define __STDC_HOSTED__ 1{{$}}
// CHECK-NEXT: {{^}}#define __STDC_NO_ATOMICS__ 1{{$}}
// CHECK-NEXT: {{^}}#define __STDC_UTF_16__ 1{{$}}
// CHECK-NEXT: {{^}}#define __STDC_UTF_32__ 1{{$}}
// CHECK-NEXT: {{^}}#define __STDC_VERSION__ 201112L{{$}}
// CHECK-NEXT: {{^}}#define __STDC__ 1{{$}}
// CHECK-NEXT: {{^}}END{{$}}

// The macros of a target are the ones of <built-in>.
// CHECK-NEXT: {{^}}x86_64 108{{$}}
// CHECK-NEXT: {{^}}#define __SIZE_TYPE__ long unsigned int{{$}}
// CHECK-NEXT: {{^}}#define __x86_64__ 1{{$}}
// CHECK-NEXT: {{^}}aarch64 107{{$}}
// CHECK-NEXT: {{^}}#define __CHAR_UNSIGNED__ 1{{$}}
// CHECK-NEXT: {{^}}#define __aarch64__ 1{{$}}

// A redefined __LINE__ is an ordinary macro and is listed.
// CHECK-NEXT: {{^}}REDEFINED{{$}}
// CHECK-NEXT: {{^}}#define __LINE__ myline{{$}}

// --debug prints the tokens to stderr, the ones of pragma runs included; the definitions still
// go to stdout, and nothing else does: all its lines are #define lines.
#pragma tail A
tail
// CHECK-NEXT: {{^}}STDOUT{{$}}
// CHECK-NEXT: {{^}}23 23{{$}}
// CHECK-NEXT: {{^}}STDERR{{$}}
// CHECK-NEXT: {{^}}tok PRAGMA   at {{.*}}driver-dM.check.c: {{ *}}[[@LINE-5]]:  2: 'pragma'{{$}}
// CHECK-NEXT: {{^}}tok IDENT    at {{.*}}driver-dM.check.c: {{ *}}[[@LINE-6]]:  9: 'tail'{{$}}
// CHECK-NEXT: {{^}}tok IDENT    at {{.*}}driver-dM.check.c: {{ *}}[[@LINE-7]]: 14: 'A'{{$}}
// CHECK-NEXT: {{^}}tok PRAGMA_END at {{.*}}driver-dM.check.c: {{ *}}[[@LINE-8]]: 15: ''{{$}}
// CHECK-NEXT: {{^}}tok IDENT    at {{.*}}driver-dM.check.c: {{ *}}[[@LINE-8]]:  1: 'tail'{{$}}

// The definitions are printed also after an error, and after a fatal one; the status is 1.
// CHECK-NEXT: {{^}}ERROR{{$}}
// CHECK-NEXT: {{^}}#define A 1{{$}}
// CHECK-NEXT: {{^}}#define __STDC_HOSTED__ 1{{$}}
// CHECK: {{^}}#define __STDC__ 1{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}FATAL{{$}}
// CHECK-NEXT: {{^}}#define A 1{{$}}
// CHECK-NEXT: {{^}}#define __STDC_HOSTED__ 1{{$}}
// CHECK: {{^}}#define __STDC__ 1{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}END{{$}}
