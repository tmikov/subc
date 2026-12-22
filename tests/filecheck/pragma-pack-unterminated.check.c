// RUN: { o() { echo "== $1"; shift; %subc -fsyntax-only --target=x86_64-linux-gnu "$@" 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^(warning|error|note): '; }; echo BEGIN; o "default" %s; o "-w" -w %s; o "-pedantic-errors" -pedantic-errors %s; o "default push" %S/Inputs/pack-eof/default-push.c; o "zero" %S/Inputs/pack-eof/zero.c; o "balanced" %S/Inputs/pack-eof/balanced.c; o "headers" -isystem %S/Inputs/pack-eof/sys -iquote %S/Inputs/pack-eof/user %S/Inputs/pack-eof/headers.c; echo END; } | %filecheck %s
// A `#pragma pack (push, ...)` left on the stack at the end of the translation unit: Clang's
// warning at each push, the newest first (on by default, silent in a system header and under
// -w), before the end's tentative definitions; with the note suggesting `pop` at the innermost
// one when the value in force is the default one (after `pack()`, or with no pragma before the
// push, then with no location).

#pragma pack(push, 1)
#pragma pack(push, 2)
#pragma pack()
int t[];

// CHECK: BEGIN
// CHECK-NEXT: == default
// CHECK-NEXT: {{.*}}pragma-pack-unterminated.check.c:9:9: warning: unterminated '#pragma pack (push, ...)' at end of file
// CHECK-NEXT: {{.*}}pragma-pack-unterminated.check.c:10:9: note: did you intend to use '#pragma pack (pop)' instead of '#pragma pack()'?
// CHECK-NEXT: {{.*}}pragma-pack-unterminated.check.c:8:9: warning: unterminated '#pragma pack (push, ...)' at end of file
// CHECK-NEXT: {{.*}}pragma-pack-unterminated.check.c:11:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: == -w
// CHECK-NEXT: == -pedantic-errors
// CHECK-NEXT: {{.*}}pragma-pack-unterminated.check.c:9:9: warning: unterminated '#pragma pack (push, ...)' at end of file
// CHECK-NEXT: {{.*}}pragma-pack-unterminated.check.c:10:9: note: did you intend to use '#pragma pack (pop)' instead of '#pragma pack()'?
// CHECK-NEXT: {{.*}}pragma-pack-unterminated.check.c:8:9: warning: unterminated '#pragma pack (push, ...)' at end of file
// CHECK-NEXT: {{.*}}pragma-pack-unterminated.check.c:11:5: warning: tentative array definition assumed to have one element
// CHECK-NEXT: == default push
// CHECK-NEXT: {{.*}}default-push.c:1:9: warning: unterminated '#pragma pack (push, ...)' at end of file
// CHECK-NEXT: note: did you intend to use '#pragma pack (pop)' instead of '#pragma pack()'?
// CHECK-NEXT: == zero
// CHECK-NEXT: {{.*}}zero.c:1:9: warning: unterminated '#pragma pack (push, ...)' at end of file
// CHECK-NEXT: == balanced
// CHECK-NEXT: == headers
// CHECK-NEXT: {{.*}}headers.c:1:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}sys-push.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}headers.c:2:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}user-push.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}user-push.h:1:9: warning: unterminated '#pragma pack (push, ...)' at end of file
// CHECK-NEXT: END
