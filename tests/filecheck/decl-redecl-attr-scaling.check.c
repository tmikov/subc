// RUN: { t=%t; { yes 'void f(void);' | head -n 60000; echo 'void f(void) {}'; yes 'void f(void) __attribute__((unused));' | head -n 40000; } > "$t.c"; echo BEGIN; (ulimit -t 15; %subc -fsyntax-only -ferror-limit=0 "$t.c" > "$t.out" 2>&1); grep -c "warning: attribute declaration must precede definition" "$t.out"; grep -c "note: previous definition is here" "$t.out"; echo END; } | %filecheck %s

// Attributes added after a definition, in linear time: 60000 declarations of a function, its
// definition, then 40000 declarations with `unused`, each reported as Clang 18 reports it. Each
// one finds the attributes of the declarations before the definition on the definition itself. The
// limit is one of processor time, which other programs do not use up: 15 s, where 0.6 s are enough
// (3 s with sanitizers) and a walk of the declarations takes 25 s.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}40000{{$}}
// CHECK-NEXT: {{^}}40000{{$}}
// CHECK-NEXT: {{^}}END{{$}}
