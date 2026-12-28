// RUN: { echo BEGIN; %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; echo END; } | grep -E '^(BEGIN|END)$|^[^ ]+: (error|warning|note): ' | %filecheck %s

// Attributes on parameters without a name, and on one whose name another has, which loses it: the
// diagnostics that name what the attribute is on have '' then, as Clang 18's.
// clang-format off
// CHECK: {{^}}BEGIN{{$}}
void p01(int __attribute__((weakref)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: weakref declaration of '' must also have an alias attribute{{$}}
void p02(int __attribute__((weakref("g"))));
void p03(int a, int a __attribute__((weakref)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: redefinition of parameter 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: error: weakref declaration of '' must also have an alias attribute{{$}}
void p04(int (*)(int) __attribute__((weakref)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: weakref declaration of '' must also have an alias attribute{{$}}
int p05 = sizeof(void (*)(int __attribute__((weakref))));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:46: error: weakref declaration of '' must also have an alias attribute{{$}}
void p06(void) { extern void g(int __attribute__((weakref)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:51: error: weakref declaration of '' must also have an alias attribute{{$}}
  (void)(void (*)(int __attribute__((weakref))))0; }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: weakref declaration of '' must also have an alias attribute{{$}}
void p07(int __attribute__((weakref))) { }
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: weakref declaration of '' must also have an alias attribute{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:38: warning: omitting the parameter name in a function definition is a C23 extension{{$}}
void p08(int __attribute__((nomerge)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: 'nomerge' attribute is ignored because '' is not a function pointer{{$}}
void p09(int *__attribute__((nomerge)), int (*)(int) __attribute__((nomerge)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:30: warning: 'nomerge' attribute is ignored because '' is not a function pointer{{$}}
void p10(int a, int a __attribute__((nomerge)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:21: error: redefinition of parameter 'a'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:14: note: previous declaration is here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:38: warning: 'nomerge' attribute is ignored because '' is not a function pointer{{$}}
void p11(int __attribute__((alias("g"))),
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: 'alias' attribute only applies to functions and global variables{{$}}
    int __attribute__((weakref("g"), alias("g"), alias("g"))));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:38: error: 'alias' attribute only applies to functions and global variables{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:50: error: 'alias' attribute only applies to functions and global variables{{$}}
void p12(int __attribute__((ifunc("g"))), int __attribute__((ifunc("g"), weakref)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: 'ifunc' attribute only applies to functions{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:62: warning: 'ifunc' attribute only applies to functions{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:62: error: weakref declaration of '' must also have an alias attribute{{$}}
void p13(int __attribute__((cleanup(p01))), int __attribute__((section("s"))),
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: 'cleanup' attribute only applies to local variables{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:64: error: 'section' attribute only applies to functions, global variables, Objective-C methods, and Objective-C properties{{$}}
    int __attribute__((section(""))));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: 'section' attribute only applies to functions, global variables, Objective-C methods, and Objective-C properties{{$}}
void p14(int __attribute__((weak)), int __attribute__((weak_import)), int __attribute__((naked)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:56: warning: 'weak_import' attribute cannot be specified on a definition{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:90: warning: 'naked' attribute only applies to functions{{$}}
void p15(int __attribute__((tls_model("x"))), int __attribute__((tls_model("local-exec"))));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: error: 'tls_model' attribute only applies to thread-local variables{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:66: error: 'tls_model' attribute only applies to thread-local variables{{$}}
void p16(int __attribute__((used)), int __attribute__((retain)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: 'used' attribute only applies to variables with non-local storage, functions, and Objective-C methods{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:56: warning: 'retain' attribute only applies to variables with non-local storage, functions, and Objective-C methods{{$}}
void p17(int __attribute__((mode(DI))), int __attribute__((mode(x))),
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:60: error: unknown machine mode 'x'{{$}}
    int __attribute__((mode(__XI__))));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: error: unsupported machine mode '__XI__'{{$}}
void p18(int __attribute__((aligned)), int __attribute__((aligned(3))),
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:59: error: requested alignment is not a power of 2{{$}}
    int __attribute__((packed)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: 'packed' attribute ignored{{$}}
void p19(int __attribute__((pure)), int __attribute__((const)),
    int __attribute__((warn_unused_result)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: 'warn_unused_result' attribute only applies to Objective-C methods, enums, structs, unions, classes, functions, function pointers, and typedefs{{$}}
void p20(int __attribute__((noreturn)), int __attribute__((overloadable)),
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: 'noreturn' only applies to function types; type here is 'int'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:60: error: 'overloadable' attribute only applies to functions{{$}}
    int __attribute__((gnu_inline)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:24: warning: 'gnu_inline' attribute only applies to functions{{$}}
void p21(int __attribute__((transparent_union)), int __attribute__((deprecated)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: 'transparent_union' attribute only applies to unions{{$}}
void p22(int __attribute__((ms_abi)), int __attribute__((common)));
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:29: warning: 'ms_abi' only applies to function types; type here is 'int'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
