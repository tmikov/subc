// RUN: { ! %subc -E %s 2>&1 1>&-; } | %filecheck %s
// RUN: { ! %subc -h 2>&1 1>&-; } | %filecheck %s
// RUN: if [ -e /dev/full ]; then { ! %subc -E %s 2>&1 >/dev/full; } | %filecheck %s; fi

// An output that cannot be written (stdout closed, or a full device) is an error: the exit code
// is not 0.
// CHECK: Error: cannot write the output
int x;
