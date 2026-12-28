// RUN: { echo BEGIN; ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 | grep -E '^[^ ]+:[0-9]+:[0-9]+: '; echo END; } | %filecheck %s

// The attributes of function types in the name of a type. The expectations are Clang 18's.

int s1 = sizeof(int __attribute__((noreturn(1))));
int s2 = sizeof(int (*)(void) __attribute__((noreturn(1))));
int s3 = sizeof(int (*)(int __attribute__((noreturn(1)))));
int s4=sizeof(int * __attribute__((noreturn(1))));
int s5=sizeof(int * __attribute__((cdecl(1))));
int s6=(int __attribute__((noreturn(1),cdecl(1))))1;
int s7=__alignof__(__attribute__((noreturn(1))) int);
int t1 = sizeof(int __attribute__((noreturn(1))) (*)(void));
int t2 = sizeof(int __attribute__((cdecl(1))) (*)(void));
int t3 = sizeof(int __attribute__((cdecl(1))) (void));
int t4 = sizeof(int __attribute__((ms_abi(1), noreturn(2))) *(*)(void));
int t5 = sizeof(int (__attribute__((noreturn(1))) *)(void));
int t6 = sizeof(int (__attribute__((stdcall(1))) *)(void));
int t7 = sizeof(int (__attribute__((stdcall)) *)(void));
int __attribute__((stdcall)) (*t8)(void);
int t9 = sizeof(int (__attribute__((pcs("aapcs"))) *)(void));

// CHECK: {{^}}BEGIN{{$}}
// CHECK-NEXT: {{.*}}.c:5:36: error: 'noreturn' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:6:31: error: expected ')'
// CHECK-NEXT: {{.*}}.c:6:16: note: to match this '('
// CHECK-NEXT: {{.*}}.c:7:44: error: 'noreturn' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:8:36: error: 'noreturn' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:9:36: warning: 'cdecl' only applies to function types; type here is 'int *'
// CHECK-NEXT: {{.*}}.c:10:28: error: 'noreturn' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:10:40: warning: 'cdecl' only applies to function types; type here is 'int'
// CHECK-NEXT: {{.*}}.c:11:35: error: 'noreturn' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:12:36: error: 'noreturn' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:13:36: error: 'cdecl' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:14:36: error: 'cdecl' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:15:36: error: 'ms_abi' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:15:47: error: 'noreturn' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:16:37: error: 'noreturn' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:17:37: error: 'stdcall' attribute takes no arguments
// CHECK-NEXT: {{.*}}.c:18:37: warning: 'stdcall' calling convention is not supported for this target
// CHECK-NEXT: {{.*}}.c:19:20: warning: 'stdcall' calling convention is not supported for this target
// CHECK-NEXT: {{.*}}.c:20:37: warning: 'pcs' calling convention is not supported for this target
// CHECK-NEXT: {{^}}END{{$}}
