// RUN: { echo BEGIN; %subc -E %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

before
#warning this is a "warning" text
after

// CHECK: {{^}}BEGIN{{$}}
// CHECK: {{.*}}.c:[[@LINE-4]]:2: warning: this is a "warning" text
// The directive leaves no token: only the empty line it stood on.
// CHECK: {{^}}before{{$}}
// CHECK-NEXT: {{^}}{{$}}
// CHECK-NEXT: {{^}}after{{$}}
// CHECK: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
