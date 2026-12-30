// RUN: { ! %subc --target=x86_64-linux-gnu -fsyntax-only -ferror-limit=0 %s 2>&1; echo END; } | grep -E '^END|: (error|warning): ' | %filecheck %s

// The annotations `__attribute__((fallthrough));` that no label of a `switch` follows, as Clang 18
// reports them, at the end of the function, after its other warnings.

#define fallthrough __attribute__((fallthrough))

int work(int);

// What programs do with them.
void goodPlaces(int x) {
  switch (x) {
  case 0:
    work(0);
    fallthrough;
  case 1:
    if (work(1))
      break;
    fallthrough;
  case 2: {
    work(2);
    fallthrough;
  }
  case 3:
    if (x)
      fallthrough;
    else
      return;
  case 4:
    if (x) {
      work(3);
      fallthrough;
    } else {
      fallthrough;
    }
  case 5:
    fallthrough;
  again:;
  case 6:
    do {
      work(x);
      fallthrough;
    case 7:
      work(7);
    } while (x--);
    if (x)
      goto again;
    fallthrough;
  default:
    work(8);
  }
}

// Control never comes to these.
void notReached(int x) {
  switch (x) {
  case 0:
    return;
    fallthrough;
  case 1:
    for (;;)
      work(1);
    fallthrough;
    x++;
  default:
    work(2);
  }
}

int badPlaces(int x) {
  switch (x) {
  case 0:
    fallthrough;
    work(0);
  case 1:
    fallthrough;
    break;
  case 2:
    fallthrough;
    fallthrough;
  case 3:
    while (x--)
      fallthrough;
  case 4:
    if (x)
      fallthrough;
    x++;
  case 5:
    fallthrough;
    int y = 1;
  default:
    fallthrough;
  }
  x = x << 40;
// CHECK: {{^}}{{.*}}:[[@LINE-1]]:9: warning: shift count >= width of type{{$}}
}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:1: warning: non-void function does not return a value{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-25]]:5: error: fallthrough annotation does not directly precede switch label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-23]]:5: error: fallthrough annotation does not directly precede switch label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-21]]:5: error: fallthrough annotation does not directly precede switch label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-18]]:7: error: fallthrough annotation does not directly precede switch label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-16]]:7: error: fallthrough annotation does not directly precede switch label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-14]]:5: error: fallthrough annotation does not directly precede switch label{{$}}
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-12]]:5: error: fallthrough annotation does not directly precede switch label{{$}}

// After an error the functions are not looked at as a whole.
int afterAnError(int x) {
  switch (x) {
  case 0:
    fallthrough;
    x++;
  case 1:
    return 1;
  }
}

void outside(int x) {
  while (x) {
    fallthrough;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:5: error: fallthrough annotation is outside switch statement{{$}}
  }
  switch (x)
  case 1:
    fallthrough;
  fallthrough;
// CHECK-NEXT: {{^}}{{.*}}:[[@LINE-1]]:3: error: fallthrough annotation is outside switch statement{{$}}
}
// CHECK-NEXT: {{^}}END{{$}}
