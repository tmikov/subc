// RUN: { t=$(mktemp "${TMPDIR:-/tmp}/subc-attr-scaling-XXXXXX"); { yes 'void f(void);' | head -n 80000; echo 'void f(void) {}'; yes 'void f(void) __attribute__((unused));' | head -n 80000; } > "$t.c"; echo BEGIN; %subc -fsyntax-only -ferror-limit=0 "$t.c" > "$t.out" 2>&1; grep -c "warning: attribute declaration must precede definition" "$t.out"; grep -c "note: previous definition is here" "$t.out"; echo END; rm -f "$t" "$t.c" "$t.out"; } | %filecheck %s

// Attributes added after a definition, in linear time: 80000 declarations of a function, its
// definition, then 80000 declarations with `unused`, each reported as Clang 18 reports it. Each
// one finds the attributes of the declarations before the definition on the definition itself.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}80000{{$}}
// CHECK-NEXT: {{^}}80000{{$}}
// CHECK-NEXT: {{^}}END{{$}}
