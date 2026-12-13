// RUN: TZ=JST-9 SOURCE_DATE_EPOCH=86399 %subc -DUNUSED -E %s 2>&1 | %filecheck %s
__DATE__ __TIME__

// SOURCE_DATE_EPOCH gives __DATE__ and __TIME__ in UTC, whatever the time zone: the last second
// of the first day. The date is set before the buffer of the -D option.
// CHECK-NOT: {{^}}
// CHECK: {{^}}# 2 "{{.*}}/driver-date-epoch-1.check.c"{{$}}
// CHECK-NEXT: {{^}}"Jan  1 1970" "23:59:59"{{$}}
// CHECK-NOT: {{^}}
