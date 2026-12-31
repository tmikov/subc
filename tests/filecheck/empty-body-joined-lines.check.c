// The body `;` next to a `\` at the end of a line. The first token after a joined line is on the
// line of the `\` for the comparison of the lines, as in Clang, which also reports it there; its
// own place in the diagnostics here is where it stands.
// RUN: { %subc -fsyntax-only --target=x86_64-linux-gnu %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// clang-format off
int i;

// The `;` alone on the next line, right after the `\`: a warning.
void a1(void) {
  if (i) \
;
}
// After a space it is on its own line: none.
void a2(void) {
  if (i) \
 ;
}
// After two of them it is where the first one is: a warning.
void a3(void) {
  if (i)\
\
;
}
// The `)` after the `\`.
void a4(void) {
  if (i \
) ;
}
void a5(void) {
  if (i \
 ) ;
}
// The last token before the `)` of a `switch`.
void a6(void) {
  switch (\
i) ;
  switch (i\
+\
i) ;
  switch (\
 i) ;
  switch (i + 1\
2) ;
}
// Where the statement after an empty loop starts.
void a7(void) {
  while (i) ; \
i = 1;
  i = 2; \
while (i) ;
     i = 1;
  i = 2; \
while (i) ;
            i = 1;
\
while (i) ;
 i = 1;
}
// The `;` is where the macro is defined, the `)` where it is expanded: none.
#define EMPTY_IF if (i) \
;
#define EMPTY_IF_SPACE if (i) \
 ;
void a8(void) {
  EMPTY_IF
  EMPTY_IF_SPACE
}
// CHECK: {{^}}{{.*}}.c:12:1: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:12:1: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:23:1: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:23:1: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:32:4: warning: if statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:32:4: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:42:5: warning: switch statement has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:42:5: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:48:13: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:48:13: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:54:11: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:54:11: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:57:11: warning: while loop has empty body{{$}}
// CHECK-NEXT: {{^}}{{.*}}.c:57:11: note: put the semicolon on a separate line to silence this warning{{$}}
// CHECK-NEXT: END
