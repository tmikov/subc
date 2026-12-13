// RUN: %subc -E %s 2>&1 | %filecheck %s
#define ONE 1
#define TWO 2
before
#if ONE
taken1
#else
skipped1
#endif
after1
#if TWO == 3
skipped2 don't
#define SKIPDEF
#elif TWO == 2
taken2
#if 0
skipped3
#elif ONE
taken3
#else
skipped4
#endif
#else
skipped5
#endif
after2
#ifdef SKIPDEF
skipped6
#elif defined(ONE) && !defined TWO
skipped7
#elif ONE + TWO * 2 == 5
taken4
#endif
#ifndef ONE
s1
s2
s3
s4
s5
s6
s7
#endif
ten
#if 0
s1
s2
s3
s4
s5
s6
s7
s8
s9
#endif
eleven
end

// Lines 1-56 are the input. Blank lines stand for directives and skipped lines while the gap
// is at most 10 lines; a longer gap is a line marker. No token of a skipped group is printed.
// No diagnostic: the apostrophe and the #define are in a skipped group.
// CHECK-NOT: {{.}}
// CHECK: {{^}}# 4 "{{.*}}pp-cond-output.check.c"{{$}}
// CHECK-NEXT: {{^}}before{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}taken1{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}after1{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}taken2{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}taken3{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}after2{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}taken4{{$}}
// The #ifndef group and its two directives: 10 lines between taken4 and ten.
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}ten{{$}}
// One more skipped line: 11 lines between ten and eleven.
// CHECK-NEXT: {{^}}# 55{{$}}
// CHECK-NEXT: {{^}}eleven{{$}}
// CHECK-NEXT: {{^}}end{{$}}
// CHECK-NOT: {{.}}
