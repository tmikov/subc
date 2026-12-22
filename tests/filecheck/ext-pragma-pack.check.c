// RUN: { o() { echo "== $1"; shift; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^(warning|error|note): '; }; echo BEGIN; o "default"  -isystem %S/Inputs/ext/pack %s; o "-pedantic" -pedantic -isystem %S/Inputs/ext/pack %s; o "-pedantic-errors" -pedantic-errors -isystem %S/Inputs/ext/pack %s; o "-w" -w -isystem %S/Inputs/ext/pack %s; o "system header" -pedantic -isystem %S -isystem %S/Inputs/ext/pack %S/Inputs/ext/pragma-pack-sys.c; echo END; } | %filecheck %s
// A header that leaves the #pragma pack value other than it found it: Clang's warning at the
// #include (on by default, silent in a system header and under -w), with a note at the pragma.

#include <set.h>
#pragma pack()
#include <push.h>
#pragma pack(pop)
#include <zero.h>
#pragma pack()
#include <eight.h>
#pragma pack()
#include <push-pop.h>
#include <set-reset.h>
#include <push-only.h>
#pragma pack(pop)
#include <pop-label.h>
#include <outer.h>
#pragma pack()
#include <guard.h>
#pragma pack()
#include <guard.h>
#define HEADER <set.h>
#include HEADER
#pragma pack()
  #  include   <set.h> // spaced
#pragma pack()
#pragma pack(push, 4)
#include <zero.h>
#pragma pack(pop)

// CHECK: BEGIN
// CHECK-NEXT: == default
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-29]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}set.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-29]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}push.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-29]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}zero.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-29]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}eight.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-24]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}inner.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-24]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}guard.h:3:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-22]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}set.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-22]]:16: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}set.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-21]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}zero.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: == -pedantic
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-48]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}set.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-48]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}push.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-48]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}zero.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-48]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}eight.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-43]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}inner.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-43]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}guard.h:3:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-41]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}set.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-41]]:16: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}set.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-40]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}zero.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: == -pedantic-errors
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-67]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}set.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-67]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}push.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-67]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}zero.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-67]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}eight.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-62]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}inner.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-62]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}guard.h:3:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-60]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}set.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-60]]:16: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}set.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: {{.*}}ext-pragma-pack.check.c:[[@LINE-59]]:10: warning: the current #pragma pack alignment value is modified in the included file
// CHECK-NEXT: {{.*}}zero.h:1:9: note: previous '#pragma pack' directive that modifies alignment is here
// CHECK-NEXT: == -w
// CHECK-NEXT: == system header
// CHECK-NEXT: END
