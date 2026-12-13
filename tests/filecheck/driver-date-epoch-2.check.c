// RUN: SOURCE_DATE_EPOCH=951782400 %subc -E %s 2>&1 | %filecheck %s
__DATE__ __TIME__

// SOURCE_DATE_EPOCH gives __DATE__ and __TIME__ in UTC: the leap day of a year divisible by 400.
// CHECK-NOT: {{^}}
// CHECK: {{^}}# 2 "{{.*}}/driver-date-epoch-2.check.c"{{$}}
// CHECK-NEXT: {{^}}"Feb 29 2000" "00:00:00"{{$}}
// CHECK-NOT: {{^}}
