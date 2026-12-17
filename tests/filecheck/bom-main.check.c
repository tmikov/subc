// RUN: { echo BEGIN; head -c 3 %s | od -An -tx1 | tr -d ' \n'; echo; %subc -E %s 2>&1; echo "status=$?"; echo END; } | %filecheck %s

// A main file that starts with a UTF-8 byte-order mark (its first bytes are printed): the mark
// produces no token.
int bom_main;

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{^}}efbbbf{{$}}
// CHECK-NEXT: {{^}}# 5 "{{.*}}bom-main.check.c"{{$}}
// CHECK-NEXT: {{^}}int bom_main;{{$}}
// CHECK-NEXT: {{^}}status=0{{$}}
// CHECK-NEXT: {{^}}END{{$}}
