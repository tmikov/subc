// RUN: B=$(TZ=PST8 LC_ALL=C date '+"%b %e %Y" "%H:'); O=$(env -u SOURCE_DATE_EPOCH TZ=PST8 %subc -E %s 2>&1 | tr '\n' ' '); A=$(TZ=PST8 LC_ALL=C date '+"%b %e %Y" "%H:'); { echo "$O"; case "$O" in *"$B"*|*"$A"*) echo "now=yes";; *) echo "now=no before=$B after=$A";; esac; } | %filecheck %s
__DATE__
__TIME__

// Without SOURCE_DATE_EPOCH, __DATE__ and __TIME__ are the current local date and time: the
// date and the hour that `date` gives for the same time zone just before or just after the run
// (the zone is given in the POSIX form, which needs no time zone database, and is eight hours
// from UTC, so that a time taken in UTC does not pass). The default date, used when the time is
// not available, has the year 1970.
// CHECK-NOT: {{^}}
// CHECK: {{^}}# 2 "{{.*}}/driver-date-now.check.c" "{{[A-Z][a-z][a-z] [ 0-9][0-9] [2-9][0-9][0-9][0-9]}}" "{{([01][0-9]|2[0-3]):[0-5][0-9]:([0-5][0-9]|60)}}" {{$}}
// CHECK-NEXT: {{^}}now=yes{{$}}
// CHECK-NOT: {{^}}
