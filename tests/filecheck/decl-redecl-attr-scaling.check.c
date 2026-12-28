// RUN: { t=%t; { yes 'void f(void);' | head -n 80000; echo 'void f(void) {}'; yes 'void f(void) __attribute__((unused));' | head -n 80000; } > "$t.c"; echo BEGIN; (ulimit -t 15; %subc -fsyntax-only -ferror-limit=0 "$t.c" > "$t.out" 2>&1); grep -c "warning: attribute declaration must precede definition" "$t.out"; grep -c "note: previous definition is here" "$t.out"; echo END; } | %filecheck %s

// Attributes added after a definition, in linear time: 80000 declarations of a function, its
// definition, then 80000 declarations with `unused`, each reported as Clang 18 reports it. Each
// one finds the attributes of the declarations before the definition on the definition itself. The
// limit is one of processor time, which other programs do not use up: 15 s, where 1.2 s are enough
// (5 s with sanitizers) and a walk of the declarations takes 50 s with optimization.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}80000{{$}}
// CHECK-NEXT: {{^}}80000{{$}}
// CHECK-NEXT: {{^}}END{{$}}
