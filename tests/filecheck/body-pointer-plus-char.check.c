// RUN: { %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// A pointer to characters plus a character constant; the elements of wide strings are integers.

extern int i, arr[4], *p;
extern char carr[4], *cp;
extern const char *ccp;
extern short sa[3];
extern unsigned char uca[3];
extern signed char *scp;
extern __WCHAR_TYPE__ *wp;
extern char mat[2][3];
extern void *vp;
extern unsigned short *u16;
void f(void) {
  *(arr + 'a');
  arr + 'a';
  p + 'a';
  'a' + arr;
  cp + 'a';
  carr + 'a';
  'a' + ccp;
  uca + 'a';
  scp + 'a';
  wp + L'a';
  wp + 'a';
  "abc" + 'a';
  L"abc" + 'a';
  'a' + "abc";
  sa + 'a';
  mat + 'a';
  mat[0] + 'a';
  vp + 'a';
  u16 + 'a';
  u16 + u'a';
  cp + L'a';
  cp + u'a';
  cp - 'a';
  cp += 'a';
  p += 'a';
  cp + ('a');
  cp + (char)97;
  cp + 'a' + 'b';
  arr['a'];
  cp['a'];
}
// CHECK: {{^}}{{.*}}:[[@LINE-27]]:6: warning: adding 'char' to a string pointer does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:6: note: use array indexing to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-28]]:8: warning: adding 'char' to a string pointer does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:8: note: use array indexing to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-29]]:7: warning: adding 'char' to a string pointer does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:7: note: use array indexing to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:7: warning: adding 'char' to a string pointer does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:7: note: use array indexing to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:7: warning: adding 'char' to a string pointer does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-32]]:7: note: use array indexing to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:9: warning: adding 'int' to a string does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:9: note: use array indexing to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-32]]:9: warning: adding 'char' to a string pointer does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:9: note: use array indexing to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:10: warning: adding 'int' to a string does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-34]]:10: note: use array indexing to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-34]]:7: warning: adding 'int' to a string does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:7: note: use array indexing to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-36]]:7: warning: adding 'char' to a string pointer does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-37]]:7: note: use array indexing to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:10: warning: adding 'char' to a string pointer does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-36]]:10: note: use array indexing to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:6: warning: adding 'char' to a string pointer does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-34]]:6: note: use array indexing to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-34]]:6: warning: adding 'char' to a string pointer does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-35]]:6: note: use array indexing to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-30]]:6: warning: adding 'char' to a string pointer does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-31]]:6: note: use array indexing to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-32]]:12: warning: adding 'char' to a string pointer does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-33]]:12: note: use array indexing to silence this warning{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:3: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:7: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:5: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:7: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:6: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:8: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:7: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:7: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:7: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:6: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:6: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:9: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:10: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:7: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:6: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:7: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:10: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:6: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:7: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:7: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:6: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:6: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:6: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-59]]:6: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-59]]:6: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-59]]:12: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-59]]:10: warning: expression result unused{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-60]]:3: warning: array index 97 is past the end of the array (that has type 'int[4]'){{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-100]]:1: note: array 'arr' declared here{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:9: warning: expression result unused{{$}}
int *x = arr + 'a';
char *y = carr + 'a';
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:16: warning: adding 'char' to a string pointer does not append to the string{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:16: note: use array indexing to silence this warning{{$}}
// CHECK-NEXT: {{^}}END{{$}}
