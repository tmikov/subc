// RUN: { o() { echo "== $1"; shift; %subc -fsyntax-only -ferror-limit=0 --target=x86_64-linux-gnu "$@" 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: |^(warning|error|note): '; }; echo BEGIN; o "default" -DX= %s; o "-pedantic" -DX= -pedantic %s; o "-pedantic-errors" -DX= -pedantic-errors %s; o "__extension__" -DX=__extension__ -pedantic %s; o "system header" -DX= -pedantic -isystem %S %S/Inputs/ext/asm-label-sys.c; echo END; } | %filecheck %s
// Asm labels, with `asm`, `__asm` and `__asm__`: silent.

X int f1(void) __asm("x");
X int f2(void) __asm__("y");
X extern int v1 __asm("z");
X extern int v2 __asm__("_" "w") __attribute__((unused));
X int f3(void) __asm("u") __attribute__((unused));
X int f4(void) __attribute__((unused)) __asm("t");
X typedef int T __asm("s");
int f5(void) asm("r");

// CHECK: BEGIN
// CHECK-NEXT: == default
// CHECK-NEXT: {{.*}}ext-asm-label.check.c:[[@LINE-4]]:14: error: expected function body after function declarator
// CHECK-NEXT: == -pedantic
// CHECK-NEXT: {{.*}}ext-asm-label.check.c:[[@LINE-6]]:14: error: expected function body after function declarator
// CHECK-NEXT: == -pedantic-errors
// CHECK-NEXT: {{.*}}ext-asm-label.check.c:[[@LINE-8]]:14: error: expected function body after function declarator
// CHECK-NEXT: == __extension__
// CHECK-NEXT: {{.*}}ext-asm-label.check.c:[[@LINE-10]]:14: error: expected function body after function declarator
// CHECK-NEXT: == system header
// CHECK-NEXT: {{.*}}ext-asm-label.check.c:[[@LINE-12]]:14: error: expected function body after function declarator
// CHECK-NEXT: END
