// RUN: { ! %subc -fsyntax-only %s 2>&1; } | %filecheck %s

// The body of a function definition is skipped by counting braces; an unbalanced body at the
// end of the file is Clang's `expected '}'`, at the file's last new-line, with its note.
// CHECK: {{.*}}.c:[[@LINE+6]]:2: error: expected '}'
// CHECK: {{.*}}.c:[[@LINE+2]]:13: note: to match this '{'
static int f(void) { int a[2] = {0}; if (1) { return (a[0]); } return a[1]; }
int g(void) {
  if (1) {
    return 0;
}
