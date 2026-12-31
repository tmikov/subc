// The correction of an undeclared name uses the one suggested, where it is written: a deprecated
// one without the warning, an unavailable one is not suggested, but where the uses of a declaration
// wait for its attributes. The name a statement starts with is used like any other.
//
// RUN: { ! %subc --target=x86_64-linux-gnu -ferror-limit=0 -fsyntax-only %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

int deprecatedOne __attribute__((deprecated));
int unavailableTwo __attribute__((unavailable));
struct S {
  int memberThree __attribute__((deprecated));
  int memorandumFour __attribute__((unavailable));
};

void expressions(struct S *p, int n) {
  n = 1 + deprecatedOna;
// CHECK: {{^}}{{.*}}availability-typos.check.c:[[@LINE-1]]:11: error: use of undeclared identifier 'deprecatedOna'; did you mean 'deprecatedOne'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-10]]:5: note: 'deprecatedOne' declared here{{$}}
  n = 1 + unavailableTwa;
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-1]]:11: error: use of undeclared identifier 'unavailableTwa'{{$}}
  n = p->memberThrea;
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-1]]:10: error: no member named 'memberThrea' in 'struct S'; did you mean 'memberThree'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-12]]:7: note: 'memberThree' declared here{{$}}
  n = p->memorandumFoua;
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-1]]:10: error: no member named 'memorandumFoua' in 'struct S'{{$}}
  deprecatedOna = 1;
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-1]]:3: error: use of undeclared identifier 'deprecatedOna'; did you mean 'deprecatedOne'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-20]]:5: note: 'deprecatedOne' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-3]]:3: warning: 'deprecatedOne' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-22]]:34: note: 'deprecatedOne' has been explicitly marked deprecated here{{$}}
  unavailableTwa = 1;
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-1]]:3: error: use of undeclared identifier 'unavailableTwa'; did you mean 'unavailableTwo'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-24]]:5: note: 'unavailableTwo' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-3]]:3: error: 'unavailableTwo' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-26]]:5: note: 'unavailableTwo' has been explicitly marked unavailable here{{$}}
}
int deprecated1 = sizeof(deprecatedOna);
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-1]]:26: error: use of undeclared identifier 'deprecatedOna'; did you mean 'deprecatedOne'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-31]]:5: note: 'deprecatedOne' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-3]]:26: warning: 'deprecatedOne' is deprecated{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-33]]:34: note: 'deprecatedOne' has been explicitly marked deprecated here{{$}}
int unavailable1 = sizeof(unavailableTwa);
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-1]]:27: error: use of undeclared identifier 'unavailableTwa'; did you mean 'unavailableTwo'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-35]]:5: note: 'unavailableTwo' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-3]]:27: error: 'unavailableTwo' is unavailable{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-37]]:5: note: 'unavailableTwo' has been explicitly marked unavailable here{{$}}
int deprecated2 __attribute__((deprecated)) = sizeof(deprecatedOna);
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-1]]:54: error: use of undeclared identifier 'deprecatedOna'; did you mean 'deprecatedOne'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-41]]:5: note: 'deprecatedOne' declared here{{$}}
int unavailable2 __attribute__((unavailable)) = sizeof(unavailableTwa);
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-1]]:56: error: use of undeclared identifier 'unavailableTwa'; did you mean 'unavailableTwo'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-43]]:5: note: 'unavailableTwo' declared here{{$}}
void __attribute__((unavailable)) inUnavailable(struct S *p, int n) {
  n = 1 + unavailableTwa;
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-1]]:11: error: use of undeclared identifier 'unavailableTwa'; did you mean 'unavailableTwo'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-47]]:5: note: 'unavailableTwo' declared here{{$}}
  n = p->memorandumFoua;
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-1]]:10: error: no member named 'memorandumFoua' in 'struct S'; did you mean 'memorandumFour'?{{$}}
// CHECK-NEXT: {{^}}{{.*}}availability-typos.check.c:[[@LINE-47]]:7: note: 'memorandumFour' declared here{{$}}
}
// CHECK-NEXT: END
