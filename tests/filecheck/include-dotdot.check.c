// RUN: %subc -nostdinc -E %s | %filecheck %s

// A header in a subdirectory includes "../up.h": it is found next to the header, and its name,
// as __FILE__ shows, keeps the ".." as written.
#include "Inputs/include/dotdot/sub/h.h"

// CHECK: {{^}}const char *f = "{{.*}}/Inputs/include/dotdot/sub/../up.h";{{$}}
