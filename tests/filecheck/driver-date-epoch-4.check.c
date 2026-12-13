// RUN: SOURCE_DATE_EPOCH=1709251199 %subc -E %s 2>&1 | %filecheck %s
__DATE__ __TIME__

// SOURCE_DATE_EPOCH gives __DATE__ and __TIME__ in UTC: the last second of a leap day.
// CHECK-NOT: {{^}}
// CHECK: {{^}}# 2 "{{.*}}/driver-date-epoch-4.check.c"{{$}}
// CHECK-NEXT: {{^}}"Feb 29 2024" "23:59:59"{{$}}
// CHECK-NOT: {{^}}
