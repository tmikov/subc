// RUN: { t=$(mktemp "${TMPDIR:-/tmp}/subc-brackets-XXXXXX"); { yes '_Static_assert(+ ;' | head -n 300; yes '_Static_assert(1 2);' | head -n 300; yes '_Static_assert(1, 2);' | head -n 300; i=0; while [ $i -lt 300 ]; do echo "void f$i(void) { ( [ }"; i=$((i+1)); done; echo 'int last[1];'; } > "$t.c"; echo BEGIN; %subc -fsyntax-only -ferror-limit=0 "$t.c" > "$t.out" 2>&1; grep -c "error: expected expression" "$t.out"; grep -c "error: expected ','" "$t.out"; grep -c "error: expected string literal" "$t.out"; grep -E "fatal|bracket nesting" "$t.out"; echo END; rm -f "$t" "$t.c" "$t.out"; } | %filecheck %s

// A bracket left open by an error does not count against the limit of 256 open brackets of its
// kind, which Clang 18 never reaches here: 300 `_Static_assert`s whose condition, comma or
// message is wrong (each reported once), then 300 function bodies, skipped, that leave a `(` and
// a `[` open.

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}300{{$}}
// CHECK-NEXT: {{^}}300{{$}}
// CHECK-NEXT: {{^}}300{{$}}
// CHECK-NEXT: {{^}}END{{$}}
