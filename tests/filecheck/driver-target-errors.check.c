// RUN: { %subc -E --target=bogus %s; echo "status=$?"; %subc -E --target= %s; echo "status=$?"; %subc -E --target=bogus --target=x86_64-linux-gnu %s; echo "status=$?"; %subc -dM %s; echo "status=$?"; %subc -c -dM %s; echo "status=$?"; %subc -E %s -U; echo "status=$?"; echo LAST; %subc -E --target=aarch64-linux-gnu --target=x86_64-linux-gnu %s; %subc -E --target=x86_64-linux-gnu --target=aarch64-linux-gnu %s; echo END; } 2>&1 | %filecheck %s

__x86_64__ __aarch64__

// Every --target is checked when it is read: a bad name is an error also before a good one.
// CHECK: {{^}}Error: unknown target 'bogus'{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}Error: unknown target ''{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}Error: unknown target 'bogus'{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// -dM works only with -E.
// CHECK-NEXT: {{^}}Error: -dM requires -E{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}
// CHECK-NEXT: {{^}}Error: -dM requires -E{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// -U needs a name.
// CHECK-NEXT: {{^}}Error: -U requires an argument{{$}}
// CHECK-NEXT: {{^}}status=1{{$}}

// The last --target wins.
// CHECK-NEXT: {{^}}LAST{{$}}
// CHECK: {{^}}1 __aarch64__{{$}}
// CHECK: {{^}}__x86_64__ 1{{$}}
// CHECK-NEXT: {{^}}END{{$}}
