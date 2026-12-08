// RUN: { ! %subc %s 2>&1; } | %filecheck %s

// The error is at the end of the file, just past the last character of the last line; the note
// points at the start of the comment.

int x; /* never closed
// CHECK: {{.*}}.c:[[@LINE+5]]:7: error: unterminated comment
// CHECK-NEXT: // end
// CHECK-NEXT:       ^
// CHECK-NEXT: {{.*}}.c:[[@LINE-4]]:8: note: start of comment
// CHECK-NEXT: int x; /* never closed
// end
