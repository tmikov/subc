// RUN: SOURCE_DATE_EPOCH=253402300799 %subc -E %s 2>&1 | %filecheck %s
__DATE__ __TIME__

// SOURCE_DATE_EPOCH gives __DATE__ and __TIME__ in UTC: the largest value.
// CHECK-NOT: {{^}}
// CHECK: {{^}}# 2 "{{.*}}/driver-date-epoch-3.check.c"{{$}}
// CHECK-NEXT: {{^}}"Dec 31 9999" "23:59:59"{{$}}
// CHECK-NOT: {{^}}
