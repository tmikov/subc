// REQUIRES: macos
// RUN: for t in arm64-apple-macos x86_64-apple-macos; do for first in STDINT STDATOMIC; do out=$(env -u SDKROOT %subc --target=$t -fsyntax-only -D${first}_FIRST %S/own-stdatomic-stdint.check.c 2>&1) && test -z "$out" || { echo "$t, $first: $out"; exit 1; }; done; done

// The types of subc's stdatomic.h are those of the SDK's <stdint.h> on both macOS targets.
