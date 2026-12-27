// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 -Xsubc-parse-bodies %s 2>&1 && echo END; } | grep -E '^END|^[^ ]+: (error|warning|note): ' | %filecheck %s

// The order of the warnings about converted values in an expression: Clang takes the operands of
// operators, the parts of subscripts and the arguments of calls from the last to the first, but the
// operands of comparisons, of conditional operators and of assignments in order.

extern int i, n, arr[4], *p;
int f1(char);
int f2(char, char);
int f3(char, char, char);
int f4(int, ...);
int f5(int, char);
extern int (*fp(char))(char, char);
extern char c;
struct S { int a; int d[4]; char c; int m : 3; };
extern struct S s, *ps;

void f(void) {
  i = f1(300) + f1(301);
  i = f1(302) + f1(303) + f1(304);
  i = f1(305) + (f1(306) * f1(307));
  i = arr[f1(308)] + p[f1(309)];
  i = p[f1(310) + f1(311)];
  i = (p + f1(312))[f1(313)];
  i = f1(314)[p];
  i = f2(315, 316);
  i = f3(317, 318, 319);
  i = f3(f1(320), f1(321), f1(322));
  i = fp(323)(324, 325);
  i = f1(326) < f1(327);
  i = f1(328) == f1(329) + f1(330);
  i = f1(331) && f1(332);
  i = f1(333) || f1(334) || f1(335);
  i = (f1(336), f1(337));
  i = f1(338) ? f1(339) : f1(340);
  i = f1(341) ?: f1(342);
  p[f1(343)] = f1(344);
  p[f1(345)] += f1(346);
  p[f1(347)] <<= f1(348) + f1(349);
  i = f4(f1(350), f1(351), f1(352));
  i = ((int[]){f1(353), f1(354)})[f1(355)];
  i = f1(c = 356) + f1(arr[1] = 357);
  i = f1(358) << f1(359) | f1(360);
  i = ps[f1(361)].d[f1(362)];
  i = -f1(363) + !f1(364);
  i = _Generic(1, int: f1(365)) + __builtin_choose_expr(1, f1(366), 2);
  i = (char)f1(367) + (long)f1(368);
  c = f1(369) + 370;
  c = 371 + 372;
  i = f1(1.5) + f1(2.5);
  i = f2(1.5, 373) + f2(374, 2.5);
  i = arr[c = 375] + (s.c = 376);
  if (f1(377) + f1(378)) i = 1;
  while (f1(379) & f1(380)) ;
  ps[f1(383)].m = 5000;
  ps[f1(384)].m = f1(385);
  ps[f1(386)].m += f1(387);
  c = (ps[f1(388)].c = 389);
  c = i ? f1(390) + 1000 : 1001;
  c = f1(391) ? 1002 : 1003;
  return (void)(f1(381) + f1(382));
}
// CHECK: {{^}}{{.*}}:[[@LINE-13]]:20: warning: implicit conversion from 'double' to 'char' changes value from 2.5 to 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:10: warning: implicit conversion from 'double' to 'char' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:30: warning: implicit conversion from 'double' to 'char' changes value from 2.5 to 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-15]]:10: warning: implicit conversion from 'double' to 'char' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:17: warning: implicit truncation from 'int' to bit-field changes value from 5000 to 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-49]]:20: warning: implicit conversion from 'int' to 'char' changes value from 301 to 45{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-50]]:10: warning: implicit conversion from 'int' to 'char' changes value from 300 to 44{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-50]]:30: warning: implicit conversion from 'int' to 'char' changes value from 304 to 48{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-51]]:20: warning: implicit conversion from 'int' to 'char' changes value from 303 to 47{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-52]]:10: warning: implicit conversion from 'int' to 'char' changes value from 302 to 46{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-52]]:31: warning: implicit conversion from 'int' to 'char' changes value from 307 to 51{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-53]]:21: warning: implicit conversion from 'int' to 'char' changes value from 306 to 50{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-54]]:10: warning: implicit conversion from 'int' to 'char' changes value from 305 to 49{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-54]]:27: warning: implicit conversion from 'int' to 'char' changes value from 309 to 53{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-55]]:14: warning: implicit conversion from 'int' to 'char' changes value from 308 to 52{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-55]]:22: warning: implicit conversion from 'int' to 'char' changes value from 311 to 55{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-56]]:12: warning: implicit conversion from 'int' to 'char' changes value from 310 to 54{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-56]]:24: warning: implicit conversion from 'int' to 'char' changes value from 313 to 57{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-57]]:15: warning: implicit conversion from 'int' to 'char' changes value from 312 to 56{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-57]]:10: warning: implicit conversion from 'int' to 'char' changes value from 314 to 58{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-57]]:15: warning: implicit conversion from 'int' to 'char' changes value from 316 to 60{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-58]]:10: warning: implicit conversion from 'int' to 'char' changes value from 315 to 59{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-58]]:20: warning: implicit conversion from 'int' to 'char' changes value from 319 to 63{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-59]]:15: warning: implicit conversion from 'int' to 'char' changes value from 318 to 62{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-60]]:10: warning: implicit conversion from 'int' to 'char' changes value from 317 to 61{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-60]]:31: warning: implicit conversion from 'int' to 'char' changes value from 322 to 66{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-61]]:22: warning: implicit conversion from 'int' to 'char' changes value from 321 to 65{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-62]]:13: warning: implicit conversion from 'int' to 'char' changes value from 320 to 64{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-62]]:20: warning: implicit conversion from 'int' to 'char' changes value from 325 to 69{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-63]]:15: warning: implicit conversion from 'int' to 'char' changes value from 324 to 68{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-64]]:10: warning: implicit conversion from 'int' to 'char' changes value from 323 to 67{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-64]]:10: warning: implicit conversion from 'int' to 'char' changes value from 326 to 70{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-65]]:20: warning: implicit conversion from 'int' to 'char' changes value from 327 to 71{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-65]]:10: warning: implicit conversion from 'int' to 'char' changes value from 328 to 72{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-66]]:31: warning: implicit conversion from 'int' to 'char' changes value from 330 to 74{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-67]]:21: warning: implicit conversion from 'int' to 'char' changes value from 329 to 73{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-67]]:21: warning: implicit conversion from 'int' to 'char' changes value from 332 to 76{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-68]]:10: warning: implicit conversion from 'int' to 'char' changes value from 331 to 75{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-68]]:32: warning: implicit conversion from 'int' to 'char' changes value from 335 to 79{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-69]]:21: warning: implicit conversion from 'int' to 'char' changes value from 334 to 78{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-70]]:10: warning: implicit conversion from 'int' to 'char' changes value from 333 to 77{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-70]]:20: warning: implicit conversion from 'int' to 'char' changes value from 337 to 81{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-71]]:11: warning: implicit conversion from 'int' to 'char' changes value from 336 to 80{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-71]]:10: warning: implicit conversion from 'int' to 'char' changes value from 338 to 82{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-72]]:20: warning: implicit conversion from 'int' to 'char' changes value from 339 to 83{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-73]]:30: warning: implicit conversion from 'int' to 'char' changes value from 340 to 84{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-73]]:10: warning: implicit conversion from 'int' to 'char' changes value from 341 to 85{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-74]]:21: warning: implicit conversion from 'int' to 'char' changes value from 342 to 86{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-74]]:8: warning: implicit conversion from 'int' to 'char' changes value from 343 to 87{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-75]]:19: warning: implicit conversion from 'int' to 'char' changes value from 344 to 88{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-75]]:8: warning: implicit conversion from 'int' to 'char' changes value from 345 to 89{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-76]]:20: warning: implicit conversion from 'int' to 'char' changes value from 346 to 90{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-76]]:8: warning: implicit conversion from 'int' to 'char' changes value from 347 to 91{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-77]]:31: warning: implicit conversion from 'int' to 'char' changes value from 349 to 93{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-78]]:21: warning: implicit conversion from 'int' to 'char' changes value from 348 to 92{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-78]]:31: warning: implicit conversion from 'int' to 'char' changes value from 352 to 96{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-79]]:22: warning: implicit conversion from 'int' to 'char' changes value from 351 to 95{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-80]]:13: warning: implicit conversion from 'int' to 'char' changes value from 350 to 94{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-80]]:38: warning: implicit conversion from 'int' to 'char' changes value from 355 to 99{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-81]]:28: warning: implicit conversion from 'int' to 'char' changes value from 354 to 98{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-82]]:19: warning: implicit conversion from 'int' to 'char' changes value from 353 to 97{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-82]]:14: warning: implicit conversion from 'int' to 'char' changes value from 356 to 100{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-82]]:31: warning: implicit conversion from 'int' to 'char' changes value from 360 to 104{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-83]]:21: warning: implicit conversion from 'int' to 'char' changes value from 359 to 103{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-84]]:10: warning: implicit conversion from 'int' to 'char' changes value from 358 to 102{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-84]]:24: warning: implicit conversion from 'int' to 'char' changes value from 362 to 106{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-85]]:13: warning: implicit conversion from 'int' to 'char' changes value from 361 to 105{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-85]]:22: warning: implicit conversion from 'int' to 'char' changes value from 364 to 108{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-86]]:11: warning: implicit conversion from 'int' to 'char' changes value from 363 to 107{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-86]]:63: warning: implicit conversion from 'int' to 'char' changes value from 366 to 110{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-87]]:27: warning: implicit conversion from 'int' to 'char' changes value from 365 to 109{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-87]]:32: warning: implicit conversion from 'int' to 'char' changes value from 368 to 112{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-88]]:16: warning: implicit conversion from 'int' to 'char' changes value from 367 to 111{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-88]]:10: warning: implicit conversion from 'int' to 'char' changes value from 369 to 113{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-88]]:11: warning: implicit conversion from 'int' to 'char' changes value from 743 to -25{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-87]]:25: warning: implicit conversion from 'int' to 'char' changes value from 374 to 118{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-88]]:15: warning: implicit conversion from 'int' to 'char' changes value from 373 to 117{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-88]]:29: warning: implicit conversion from 'int' to 'char' changes value from 376 to 120{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-89]]:15: warning: implicit conversion from 'int' to 'char' changes value from 375 to 119{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-89]]:20: warning: implicit conversion from 'int' to 'char' changes value from 378 to 122{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-90]]:10: warning: implicit conversion from 'int' to 'char' changes value from 377 to 121{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-90]]:23: warning: implicit conversion from 'int' to 'char' changes value from 380 to 124{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-91]]:13: warning: implicit conversion from 'int' to 'char' changes value from 379 to 123{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-91]]:9: warning: implicit conversion from 'int' to 'char' changes value from 383 to 127{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-91]]:9: warning: implicit conversion from 'int' to 'char' changes value from 384 to -128{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-92]]:22: warning: implicit conversion from 'int' to 'char' changes value from 385 to -127{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-92]]:9: warning: implicit conversion from 'int' to 'char' changes value from 386 to -126{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-93]]:23: warning: implicit conversion from 'int' to 'char' changes value from 387 to -125{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-93]]:14: warning: implicit conversion from 'int' to 'char' changes value from 388 to -124{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-94]]:24: warning: implicit conversion from 'int' to 'char' changes value from 389 to -123{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-94]]:14: warning: implicit conversion from 'int' to 'char' changes value from 390 to -122{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-95]]:28: warning: implicit conversion from 'int' to 'char' changes value from 1001 to -23{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-95]]:10: warning: implicit conversion from 'int' to 'char' changes value from 391 to -121{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-96]]:17: warning: implicit conversion from 'int' to 'char' changes value from 1002 to -22{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-97]]:24: warning: implicit conversion from 'int' to 'char' changes value from 1003 to -21{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-97]]:30: warning: implicit conversion from 'int' to 'char' changes value from 382 to 126{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-98]]:20: warning: implicit conversion from 'int' to 'char' changes value from 381 to 125{{$}}
int g1 = sizeof(int[f1(400) + f1(401)]);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:34: warning: implicit conversion from 'int' to 'char' changes value from 401 to -111{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:24: warning: implicit conversion from 'int' to 'char' changes value from 400 to -112{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:10: error: initializer element is not a compile-time constant{{$}}
int g2 = 1 ? f1(402) + f1(403) : f2(404, 405);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:27: warning: implicit conversion from 'int' to 'char' changes value from 403 to -109{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:17: warning: implicit conversion from 'int' to 'char' changes value from 402 to -110{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:42: warning: implicit conversion from 'int' to 'char' changes value from 405 to -107{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:37: warning: implicit conversion from 'int' to 'char' changes value from 404 to -108{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:10: error: initializer element is not a compile-time constant{{$}}
int g3 = f3(406, 407, 408) + p[f1(409)];
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:35: warning: implicit conversion from 'int' to 'char' changes value from 409 to -103{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:23: warning: implicit conversion from 'int' to 'char' changes value from 408 to -104{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:18: warning: implicit conversion from 'int' to 'char' changes value from 407 to -105{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:13: warning: implicit conversion from 'int' to 'char' changes value from 406 to -106{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:28: error: initializer element is not a compile-time constant{{$}}
struct S g4 = {f1(410) + f1(411), {f1(412), f1(413)}, f1(414) - f1(415) };
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:68: warning: implicit conversion from 'int' to 'char' changes value from 415 to -97{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:58: warning: implicit conversion from 'int' to 'char' changes value from 414 to -98{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:48: warning: implicit conversion from 'int' to 'char' changes value from 413 to -99{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-4]]:39: warning: implicit conversion from 'int' to 'char' changes value from 412 to -100{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:29: warning: implicit conversion from 'int' to 'char' changes value from 411 to -101{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:19: warning: implicit conversion from 'int' to 'char' changes value from 410 to -102{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:24: error: initializer element is not a compile-time constant{{$}}
void g(double d) {
  c = d ?: 1.5;
  c = i ?: 1000;
  c = 1000 ?: i;
  c = (d = 1.5) ?: 2.5;
  i = !(f1(500) ?: 1);
  i = (c = 501) ?: (c = 502);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:12: warning: implicit conversion from 'double' to 'char' changes value from 1.5 to 1{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:20: warning: implicit conversion from 'double' to 'char' changes value from 2.5 to 2{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:12: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:7: warning: implicit conversion from 'int' to 'char' changes value from 1000 to -24{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:12: warning: implicit conversion from 'int' to 'char' changes value from 500 to -12{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:12: warning: implicit conversion from 'int' to 'char' changes value from 501 to -11{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:25: warning: implicit conversion from 'int' to 'char' changes value from 502 to -10{{$}}
int g5 = f5((int){5000000000}, 5000000000);
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:32: warning: implicit conversion from 'long' to 'char' changes value from 5000000000 to 0{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-2]]:19: warning: implicit conversion from 'long' to 'int' changes value from 5000000000 to 705032704{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-3]]:10: error: initializer element is not a compile-time constant{{$}}

// An assignment converted, whose left operand is checked once.
enum OE { OA };
enum OF { OB };
enum OG { OC };
extern enum OE en;
extern enum OF ef;
extern enum OG eg;
int fe(enum OE, enum OF);
extern struct SE { enum OE e : 3; } se;
void assigned(void) {
  en = (ef = OB);
  en = (ef = OC);
  fe((ef = OC), (eg = OA));
  se.e = (ef = OC);
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:12: warning: implicit conversion from enumeration type 'enum OF' to different enumeration type 'enum OE'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-5]]:12: warning: implicit conversion from enumeration type 'enum OF' to different enumeration type 'enum OE'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:14: warning: implicit conversion from enumeration type 'enum OG' to different enumeration type 'enum OF'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-6]]:21: warning: implicit conversion from enumeration type 'enum OG' to different enumeration type 'enum OF'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-7]]:23: warning: implicit conversion from enumeration type 'enum OE' to different enumeration type 'enum OG'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-8]]:10: warning: implicit conversion from enumeration type 'enum OF' to different enumeration type 'enum OE'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:12: warning: implicit conversion from enumeration type 'enum OG' to different enumeration type 'enum OF'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-9]]:14: warning: implicit conversion from enumeration type 'enum OF' to different enumeration type 'enum OE'{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-10]]:16: warning: implicit conversion from enumeration type 'enum OG' to different enumeration type 'enum OF'{{$}}
// CHECK-NEXT: {{^}}END{{$}}
