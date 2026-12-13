// RUN: SOURCE_DATE_EPOCH=1709251200 %subc -E %s 2>&1 | %filecheck %s
__DATE__ __TIME__

// SOURCE_DATE_EPOCH gives __DATE__ and __TIME__ in UTC: the first second after a leap day.
// CHECK-NOT: {{^}}
// CHECK: {{^}}# 2 "{{.*}}/driver-date-epoch-5.check.c"{{$}}
// CHECK-NEXT: {{^}}"Mar  1 2024" "00:00:00"{{$}}
// CHECK-NOT: {{^}}
